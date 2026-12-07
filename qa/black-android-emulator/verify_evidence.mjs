import { readFileSync } from "node:fs";

function requireEvidence(condition, message){if(!condition)throw Error(message)}

function verifyEvidence(records){
  const expected=[
    [46345708913,141607380712,"bd5d75bb07794f0f939770619dc8e7103d0e2f83"],
    [46347608932,141613490009,"c0d37d1952ed66d7e5d2baaacd7c78d4554f58ee"],
    [46349480266,141619443654,"dcea2df0509f236d3e45aa4c5f2f6b2f0cd95f35"],
    [46351688184,141626453717,"2e6da4edb975f885f9f46258ff6af2b094311127"],
    [46353825327,141633163566,"718af6c0ccae2d9fdaae22002e77ed28f8fd730d"],
    [46356071421,141640339544,"7c1abd71972800389291f4778f952ae3eb25897e"]
  ];
  requireEvidence(records.length===expected.length,"record count");
  const byRun=new Map();
  for(const [run,job,sha] of expected){
    const matches=records.filter(r=>r.run===run);
    requireEvidence(matches.length===1,"missing or duplicate run "+run);
    const r=matches[0],a=r.aggregate;
    requireEvidence(r.job===job&&r.sourceRevision===sha,"provenance mismatch "+run);
    requireEvidence(a.schema===1&&a.gameApkBuilt===false&&a.privateAssetsUsed===false&&a.sharedGameplayVerified===false,"scope mismatch "+run);
    byRun.set(run,r);
  }
  const a=id=>byRun.get(id).aggregate;
  requireEvidence(a(46345708913).success===false&&a(46345708913).failureStage==="host_screenshot","first partial run not preserved");
  requireEvidence(a(46347608932).success===false&&a(46347608932).roles.host.timing.deviceShellProgressDuringLongObserverGap===true&&a(46347608932).roles.guest.timing.deviceShellProgressDuringLongObserverGap===false,"uncovered guest interval lost");
  for(const id of [46349480266,46351688184,46353825327]){
    const p=a(id);
    requireEvidence(p.success===true&&p.hostKvmApiVersion===12&&p.emulatorAccelerationUsable===true&&p.twoDistinctOnlineSerials===true&&p.distinctScreenshotDigests===true&&p.readyCommitProven===false&&p.gameApkInstalled===false,"stock pair baseline "+id);
    requireEvidence(p.roles.host.serial!==p.roles.guest.serial,"duplicate serials "+id);
    requireEvidence(p.roles.host.screenshotMetrics.sha256!==p.roles.guest.screenshotMetrics.sha256,"duplicate screenshot digest "+id);
    for(const role of ["host","guest"]){
      const r=p.roles[role],s=r.screenshotMetrics,t=r.timing,g=r.graphics;
      requireEvidence(r.abi.primaryAbi==="x86_64"&&r.abi.kernelMachine==="x86_64"&&r.abi.nativeArmVerified===false,"guest ABI "+id+" "+role);
      requireEvidence(g.glesReported===true&&g.vulkanEnumeration==="physical_devices_enumerated","graphics enumeration "+id+" "+role);
      requireEvidence(s.width===720&&s.height===1280&&s.sampledPixels===1056&&s.nonuniform===true&&s.stockSettingsForeground===true&&/^[0-9a-f]{64}$/.test(s.sha256)&&r.foregroundDiagnostic.afterCapture.settingsConfirmed===true,"screen evidence "+id+" "+role);
      requireEvidence(t.engineSignalAvailable===false&&t.engineContinuityProven===false&&t.deliberateObserverPause===true&&t.deviceShellProgressDuringLongObserverGap===true&&t.gaps.some(x=>x.hostObservationGapMs>1000&&x.deviceShellHeartbeatCovered===true),"timing evidence "+id+" "+role);
    }
  }
  function draw(v,role){
    requireEvidence(v.role===role&&v.verified===true&&v.drawReadbackVerified===true&&v.stage==="pixel_oracle_pass"&&v.exitCode===0&&v.vkResult===0&&v.width===32&&v.height===32&&v.trianglePixels===288&&v.clearPixels===736&&v.otherPixels===0&&v.centerMatches===true&&v.cornersClear===true,"Vulkan oracle "+role);
  }
  for(const id of [46351688184,46353825327]){
    const p=a(id);
    requireEvidence(p.bothVulkanDrawsVerified===true,"pair Vulkan "+id);
    for(const role of ["host","guest"])draw(p.roles[role].vulkanDraw,role);
  }
  const translated=a(46353825327);
  requireEvidence(translated.bothX86CpuOraclesVerified===true&&translated.bothArm64CpuViaTranslationVerified===true&&translated.bothArm64VulkanViaTranslationVerified===true&&translated.nativeArmExecutionVerified===false,"translation boundary");
  requireEvidence(byRun.get(46353825327).elfMachineChecks.length===4,"missing ELF checks");
  for(const role of ["host","guest"]){
    const r=translated.roles[role],sum=role==="host"?4142101520:2425424578;
    requireEvidence(r.abi.nativeBridge==="libndk_translation.so"&&r.x86Cpu.elfMachine===62&&r.arm64Cpu.elfMachine===183&&r.x86Cpu.verified===true&&r.arm64Cpu.verified===true&&r.x86Cpu.checksum===sum&&r.arm64Cpu.checksum===sum&&r.arm64CpuExecutionViaTranslationVerified===true&&r.arm64VulkanViaTranslationVerified===true,"translated CPU "+role);
    draw(r.arm64Vulkan,role);
  }
  const n=a(46356071421);
  requireEvidence(n.probeCompleted===true&&n.hostMachine==="aarch64"&&n.runnerArch==="ARM64"&&n.nativeLinuxArmCpu.verified===true&&n.nativeLinuxArmCpu.elfMachine===183&&n.nativeLinuxArmCpu.oracles.host.checksum===4142101520&&n.nativeLinuxArmCpu.oracles.guest.checksum===2425424578,"native Linux ARM oracle");
  requireEvidence(n.kvm.outcome==="missing_kvm_device"&&n.kvm.errno===2&&n.kvm.emptyVmCreated===false&&n.emulator.installed===false&&n.androidGuest.outcome==="blocked_by_kvm"&&n.androidGuest.attempted===false&&n.androidGuest.nativeArmAndroidBootVerified===false&&n.androidGuest.nativeArmAndroidUserspaceVerified===false&&n.androidGuest.vulkanDrawVerified===false,"native Android boundary");
  return {archivedRecordsChecked:records.length,stockPairRun:46353825327,stockPairVerified:true,translatedArm64CpuAndVulkanVerified:true,nativeLinuxArmCpuVerified:true,nativeAndroidArm64Verified:false,nativeAndroidBlocker:"missing_kvm_device",actualBlackEngineVerified:false,sharedGameplayVerified:false};
}

const ids=[46345708913,46347608932,46349480266,46351688184,46353825327,46356071421];
const records=ids.map(id=>JSON.parse(readFileSync(new URL("./evidence/"+id+".json",import.meta.url),"utf8")));
const result=verifyEvidence(records);
let negatives=0;
for(const mutate of [
 r=>r.pop(),
 r=>r[0].sourceRevision="wrong",
 r=>r[1].aggregate.roles.guest.timing.deviceShellProgressDuringLongObserverGap=true,
 r=>r[2].aggregate.roles.host.timing.engineContinuityProven=true,
 r=>r[3].aggregate.roles.guest.vulkanDraw.otherPixels=1,
 r=>r[4].aggregate.nativeArmExecutionVerified=true,
 r=>r[5].aggregate.androidGuest.nativeArmAndroidBootVerified=true,
 r=>r[5].aggregate.sharedGameplayVerified=true
]){
 const copied=JSON.parse(JSON.stringify(records));mutate(copied);
 let rejected=false;try{verifyEvidence(copied)}catch{rejected=true}
 if(!rejected)throw Error("negative control unexpectedly passed");negatives++;
}
// Batch 10b: check archived consistency, not fresh execution or cryptographic provenance.
function verifyArchivedWlan(record) {
  const require=(condition,message)=>{if(!condition)throw Error("WLAN: "+message)};
  const sha="e7ae5ba3a4fb135fbecccb2117c6a91893e2f6e2";
  const a=record.aggregate, m=a.orderMatrix, phases=m.phases, legacy=a.legacy;
  require(record.run===46672207660&&record.job===142730193997&&record.sourceRevision===sha&&
    a.schema===1&&a.evidenceKind==="owned_same_runner_udp_wlan0"&&a.run==="46672207660"&&a.sourceRevision===sha,"archive identifiers");
  require(["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified"].every(k=>a[k]===false),"scope");
  const v=a.provisionedVersionDiagnostic, lp=v.libpulseCheck;
  require(a.emulatorVersion==="37.3.10"&&a.versionAtLeast36_5===true&&a.runtimeVersionCommandSucceeded===true&&a.accelerationUsable===true&&
    v.runtimeBannerVersion===a.emulatorVersion&&v.versionExitCode===0&&a.libpulseRepair.attempted===true&&a.libpulseRepair.installAttempted===true&&a.libpulseRepair.verified===true&&
    lp.before.status==="missing"&&lp.after.status==="resolved"&&lp.aptUpdateExitCode===0&&lp.aptInstallExitCode===0,"runtime and bounded repair");
  const slots=["a","b"], directions=["aToB","bToA"];
  const strictRoute=r=>r?.exitCode===0&&r.destinationMatches===true&&r.sourceMatches===true&&
    r.interface==="wlan0"&&r.gatewayPresent===false&&r.direct===true&&r.outcome==="direct_wlan";
  const pairRoutes=r=>slots.every(k=>strictRoute(r?.[k]));
  require(m.fixedDeviceSlots===true&&m.sameBootPolicy===true&&m.roleProjectionOnly===true&&
    m.completedBothOrders===true&&m.maxSharedPacketPhases===1&&phases.length===2,"order matrix");
  function boot(p,order,mode){
    require(p.mode===mode&&p.launchOrder.join(",")===order&&p.bootReadyOrder.join(",")===order&&
      p.bootedBoth===true&&p.bootRuntimeVersionConfirmed===true&&p.logicalRolesAssignedBeforeSnapshots===false&&
      slots.every(k=>p.devices[k].abi==="x86_64"&&p.devices[k].kernel==="x86_64"&&p.bootRuntimeVersions[k]===a.emulatorVersion),"boot and role boundary");
    require(p.noPortMappingsBefore===true&&p.noPortMappingsAfter===true,"forwarding boundary");
  }
  boot(phases[0],"a,b","shared");boot(phases[1],"b,a","shared");boot(legacy,"a,b","legacy");
  require([phases[1],legacy].every(p=>JSON.stringify(p.deviceSlots)===JSON.stringify(phases[0].deviceSlots)),"fixed slot identity");
  function observations(p){
    const o=p.readinessObservation, s=o.samples;
    const snapshots=[p.preRoleSnapshots.initial,p.preRoleSnapshots.settled,...p.preRoleSnapshots.additional];
    require(o.policy==="two_consecutive_complete_stable_route_and_wifi_observations"&&o.sampleIntervalSeconds===6&&
      o.windowStartBudgetSeconds===60&&o.maxAdditionalSamples===5&&s.length===snapshots.length&&s.length>=2&&s.length<=7,"bounded observation shape");
    for(let i=0;i<s.length;i++){
      const item=s[i],snap=snapshots[i],prev=s[i-1];
      require(item.label===(i===0?"initial":i===1?"settled":"additional_"+(i-1))&&Number.isSafeInteger(item.elapsedMs)&&
        item.elapsedMs>=0&&(!prev||item.elapsedMs>prev.elapsedMs),"observation order");
      const complete=snap.bothOwnedWlanAddressesPresent===true&&snap.distinctOwnedWlanAddresses===true&&
        snap.addressesUnchangedWithinSnapshot===true&&snap.bothDirectWlanRoutes===true&&pairRoutes(snap.routeDiagnostics)&&
        slots.every(k=>snap.devices[k].ownedWlanAddressPresent===true&&snap.devices[k].wifiConnection==="enabled_connected");
      require(item.completeReadiness===complete,"snapshot completeness");
      require(i===0?item.sameAddressesAsPrevious===null:typeof item.sameAddressesAsPrevious==="boolean","address equality evidence");
      const stable=i>0&&prev.completeReadiness===true&&item.completeReadiness===true&&item.sameAddressesAsPrevious===true;
      require(item.stableCompletePair===stable,"stable observation");
      require(!stable||i===s.length-1,"no samples after stable pair");
    }
    const stable=s.at(-1).stableCompletePair;
    require(o.stableCompletePairVerified===stable&&p.addressStability===stable,"readiness summary");
    return {samples:s,snapshots,stable};
  }
  const first=observations(phases[0]),second=observations(phases[1]),control=observations(legacy);
  require(first.stable&&second.stable&&phases.every(p=>p.bothOwnedWlanAddressesPresent===true&&
    p.distinctOwnedWlanAddresses===true&&p.bothDirectWlanRoutes===true&&pairRoutes(p.routeDiagnostics)),"two stable shared orders");
  require(m.sharedPacketPhasesAttempted===1&&phases[0].directPacketsAttempted===true&&phases[0].bothDirectionsPassed===true&&
    phases[1].directPacketsAttempted===false&&phases[1].bothDirectionsPassed===false&&phases[1].directions===undefined&&phases[1].packetAdmissionRoutes===undefined,"one packet phase");
  require(Object.keys(phases[0].directions).length===2&&Object.keys(phases[0].packetAdmissionRoutes).length===2,"direction set");
  for(const k of directions){
    const d=phases[0].directions[k];
    require(pairRoutes(phases[0].packetAdmissionRoutes[k]),"packet admission route");
    require(d.passed===true&&d.zeroPeerPacketsObserved===false&&["client","server"].every(side=>{
      const x=d[side];return x.sent===4&&x.validReceived===4&&x.invalidReceived===0&&x.sequenceMask===15&&x.ioErrors===0;
    }),"packet counts");
  }
  require(legacy.directPacketsAttempted===false&&legacy.bothDirectionsPassed===false&&legacy.directions===undefined&&
    legacy.packetAdmissionRoutes===undefined&&!control.stable&&control.samples.length===7&&
    control.snapshots.every(s=>s.distinctOwnedWlanAddresses===false)&&legacy.distinctOwnedWlanAddresses===false&&
    legacy.bothOwnedWlanAddressesPresent===true&&legacy.bothDirectWlanRoutes===false&&legacy.outcome==="wlan_addresses_not_distinct_or_missing","legacy address control only");
  require(JSON.stringify(a.shared)===JSON.stringify(phases[0]),"shared summary mismatch");
  require(a.probeCompleted===true&&a.directWlanUdpVerified===true&&a.legacyControlVerified===true&&
    a.outcome==="direct_udp_and_legacy_control_verified","archived outcome");
  return {run:record.run,job:record.job,sourceRevision:sha,archivedConsistencyVerified:true,
    sharedOrdersStable:2,packetBearingSharedPhases:1,requestPackets:8,ackPackets:8,
    stableObservationElapsedMs:[first.samples.at(-1).elapsedMs,second.samples.at(-1).elapsedMs],
    legacyAddressControlVerified:true,legacyDatagramsMeasured:false,freshEmulatorExecution:false,sharedGameplayVerified:false};
}

function checkWlanNegatives(record) {
  const cases=[
    ["archive identifiers",r=>r.sourceRevision="wrong"],
    ["scope",r=>r.aggregate.sharedGameplayVerified=true],
    ["runtime and bounded repair",r=>r.aggregate.libpulseRepair.verified=false],
    ["boot and role boundary",r=>r.aggregate.orderMatrix.phases[1].bootReadyOrder.reverse()],
    ["forwarding boundary",r=>r.aggregate.orderMatrix.phases[0].noPortMappingsAfter=false],
    ["snapshot completeness",r=>r.aggregate.orderMatrix.phases[1].preRoleSnapshots.additional.at(-1).devices.a.wifiConnection="enabled_disconnected"],
    ["observation order",r=>r.aggregate.orderMatrix.phases[0].readinessObservation.samples.at(-1).elapsedMs=0],
    ["stable observation",r=>r.aggregate.orderMatrix.phases[1].readinessObservation.samples.at(-1).sameAddressesAsPrevious=false],
    ["one packet phase",r=>r.aggregate.orderMatrix.phases[1].directPacketsAttempted=true],
    ["packet counts",r=>r.aggregate.orderMatrix.phases[0].directions.aToB.client.validReceived=3],
    ["packet admission route",r=>r.aggregate.orderMatrix.phases[0].packetAdmissionRoutes.bToA.b.gatewayPresent=true],
    ["legacy address control only",r=>r.aggregate.legacy.directPacketsAttempted=true],
    ["shared summary mismatch",r=>r.aggregate.shared.bothDirectionsPassed=false],
    ["archived outcome",r=>r.aggregate.legacyControlVerified=false]
  ];
  let rejected=0;
  for(const [reason,mutate] of cases){
    const copy=JSON.parse(JSON.stringify(record));mutate(copy);
    let error;try{verifyArchivedWlan(copy)}catch(e){error=e}
    if(error?.message!=="WLAN: "+reason)throw Error("WLAN negative control did not reject at expected boundary: "+reason);
    rejected++;
  }
  return rejected;
}

const wlanRecord=JSON.parse(readFileSync(new URL("./evidence/46672207660.json",import.meta.url),"utf8"));
const wlan=verifyArchivedWlan(wlanRecord);
const wlanNegatives=checkWlanNegatives(wlanRecord);
// Batch 11/11a/12: preserve partial app-network versus x86 app-native and ARM build-only boundaries.
function verifyAppArchives(records) {
  const require=(c,m)=>{if(!c)throw Error("APP: "+m)};
  const expected=[
    [47548109370,145761291446,"6a3fdbe71c2ec915c912d53785e45db8f11391c5"],
    [47548885907,145763731878,"6af7b22ee77be7c3ea33e221c674bc9d4126c794"],
    [47550974286,145770379283,"04357a23bbe67cd638c8dfddf328247d7e733f14"]];
  require(Array.isArray(records)&&records.length===3,"record count");
  const ordered=expected.map(([id,job,sha])=>{
    const hits=records.filter(r=>r.run===id);
    require(hits.length===1,"record uniqueness");
    const r=hits[0],a=r.aggregate;
    require(r.job===job&&r.sourceRevision===sha&&a?.run===String(id)&&a.sourceRevision===sha&&a.schema===1,"archive identity");
    require(["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified","physicalPhonePairVerified","nativeArm64Verified"].every(k=>a[k]===false),"scope");
    require(a.emulatorVersion==="37.3.10"&&a.accelerationUsable===true&&a.emulatorProvisionExitCode===0&&a.publicSdkInstallExitCode===0&&
      a.runtimeDiagnostic?.launcherElfMachine===62&&a.runtimeDiagnostic?.runtimeBannerVersion===a.emulatorVersion&&a.runtimeDiagnostic?.versionExitCode===0&&
      a.libpulseRepair?.verified===true&&a.runtimeDiagnostic?.libpulseCheck?.before?.status==="missing"&&a.runtimeDiagnostic?.libpulseCheck?.after?.status==="resolved","runtime identity");
    return r;
  });
  const [first,second,native]=ordered.map(r=>r.aggregate);
  const direct=r=>r?.exitCode===0&&r.destinationMatches===true&&r.sourceMatches===true&&r.sourceField==="from"&&r.interface==="wlan0"&&r.gatewayPresent===false&&r.direct===true&&r.outcome==="direct_wlan";
  const pair=d=>d?.listenerReady===true&&d.clientStarted===true&&Object.keys(d.admissionRoutes??{}).length===2&&["a","b"].every(k=>direct(d.admissionRoutes[k]));
  const uid=x=>x?.appUidVerified===1&&x.internetPermissionGranted===1&&x.boundOwnedAddress===1;
  const selected=x=>uid(x)&&x.networkStatePermissionGranted===1&&x.explicitWifiBound===1&&x.matchingWifiNetworks===1;
  const defaults=(x,category,flag)=>x.defaultNetworkCategory===category&&x.selectedWifiIsDefault===flag;
  const zero=x=>uid(x)&&x.sent===0&&x.validReceived===0&&x.invalidReceived===0&&x.sequenceMask===0&&x.ioErrors===1&&x.resultCode===0;
  const passed=x=>selected(x)&&x.sent===4&&x.validReceived===4&&x.invalidReceived===0&&x.sequenceMask===15&&x.ioErrors===0&&x.resultCode===-1&&x.outcome==="pass"&&x.failureBoundary==="complete"&&x.errorCategory==="none";
  for(const a of [first,second]){
    require(a.evidenceKind==="owned_x86_64_app_uid_udp_wlan0"&&a.syntheticApkBuilt===true&&a.syntheticApkInstalledBoth===true&&
      a.appUidUdpVerified===false&&a.probeCompleted===false&&a.outcome==="app_packet_oracle_failed","network summary boundary");
    require(a.bootReadyOrder?.join(",")==="a,b"&&["a","b"].every(k=>a.devices?.[k]?.abi==="x86_64"&&a.devices[k].kernel==="x86_64"&&a.devices[k].bootRuntimeMatches===true)&&
      a.noPortMappingsBefore===true,"network guest identity");
    const o=a.readinessObservation,s=o?.samples;
    require(o?.policy==="two_consecutive_complete_stable_route_and_wifi_observations"&&o.stableCompletePairVerified===true&&o.outcome==="stable_complete_pair"&&
      o.sampleIntervalSeconds===6&&o.windowStartBudgetSeconds===60&&o.maxAdditionalSamples===5&&s?.length===3&&
      s.every((v,i)=>v.label===["initial","settled","additional_1"][i]&&Number.isSafeInteger(v.elapsedMs)&&v.elapsedMs>=0&&
        (!i||v.elapsedMs>s[i-1].elapsedMs)&&v.completeReadiness===(i>0)&&v.sameAddressesAsPrevious===(i===0?null:i===2)&&v.stableCompletePair===(i===2)),"readiness");
    require(Object.values(a.directions).every(pair),"direct admission");
  }
  require(first.networkSelectionPolicy===undefined&&first.failureStage==="app_udp_a_to_b"&&first.noPortMappingsAfter===undefined&&Object.keys(first.directions).join(",")==="aToB","first attempt observation boundary");
  const initial=first.directions.aToB;
  require(initial.passed===false&&zero(initial.client)&&initial.client.outcome==="socket_or_runtime_error"&&zero(initial.server)&&initial.server.outcome==="timeout","first failure");
  require(second.networkSelectionPolicy==="explicit_unique_owned_wifi_per_socket"&&second.failureStage==="app_udp_b_to_a"&&second.noPortMappingsAfter===true&&Object.keys(second.directions).sort().join(",")==="aToB,bToA","second attempt observation boundary");
  const f=second.directions.aToB,b=second.directions.bToA;
  require(f.passed===true&&passed(f.client)&&passed(f.server)&&[f.client,f.server].every(x=>defaults(x,"none",0)),"one role assignment pass");
  require(b.passed===false&&[b.client,b.server].every(x=>selected(x)&&zero(x))&&
    b.client.failureBoundary==="send_request"&&b.client.errorCategory==="access_denied"&&b.client.outcome==="socket_or_runtime_error"&&defaults(b.client,"none",0)&&
    b.server.failureBoundary==="receive"&&b.server.errorCategory==="timeout"&&b.server.outcome==="timeout"&&defaults(b.server,"wifi",1),"reverse denial");
  require(native.evidenceKind==="owned_single_x86_64_app_process_jni_vulkan"&&native.arm64RuntimeAttempted===false&&
    native.syntheticApksBuilt===true&&native.syntheticX86ApkInstalled===true&&native.appResultObserved===true&&
    native.appNativeCpuVerified===true&&native.appVulkanDrawVerified===true&&native.probeCompleted===true&&native.instrumentationResultCode===-1&&
    native.outcome==="app_jni_cpu_and_vulkan_verified","native summary boundary");
  const pins={"triangle.c":"841f3a06eb50f3078dbb9a27ef656dad5ecda853","triangle.vert":"ee6204683c6b35830330049f6c28f1fbaa7f34e5","triangle.frag":"050cead4de398ec67c22516722e6498de2668942"};
  require(Object.keys(native.drawSourceBlobs??{}).length===3&&Object.entries(pins).every(([k,v])=>native.drawSourceBlobs[k]===v),"draw source pins");
  const pk=native.packageIdentity;
  require(Object.keys(pk??{}).sort().join(",")==="arm64-v8a,x86_64"&&Object.entries({"x86_64":62,"arm64-v8a":183}).every(([abi,machine])=>{
    const x=pk[abi];return x.elfMachine===machine&&x.elfClassBits===64&&x.elfType===3&&x.nativeLibraryEntries===1&&
      [x.librarySha256,x.apkSha256].every(s=>typeof s==="string"&&/^[0-9a-f]{64}$/.test(s));
  })&&pk.x86_64.librarySha256!==pk["arm64-v8a"].librarySha256&&pk.x86_64.apkSha256!==pk["arm64-v8a"].apkSha256,"separate ABI package identity");
  const g=native.guestIdentity,app=native.application;
  require(g?.abi==="x86_64"&&g.kernel==="x86_64"&&g.api===35&&g.bootRuntimeMatches===true&&
    app?.primaryAbi==="x86_64"&&app.kernelArch==="x86_64"&&app.nativeMachine===62&&app.pointerBytes===8&&
    ["appUidVerified","process64Bit","libraryLoaded","nativeUidMatches","nativePidMatches"].every(k=>app[k]===true),"native process identity");
  require(app.cpuIterations===4096&&app.cpuHostChecksum===4142101520&&app.cpuGuestChecksum===2425424578&&app.cpuVerified===true,"native CPU oracle");
  require(app.boundary==="complete"&&app.outcome==="pass"&&Array.isArray(app.draws)&&app.draws.length===2&&app.draws.every((d,i)=>
    d.role===["host","guest"][i]&&d.stage==="pixel_oracle_pass"&&d.returnCode===0&&d.vkResult===0&&d.apiVersion===4206592&&
    d.width===32&&d.height===32&&d.trianglePixels===288&&d.clearPixels===736&&d.otherPixels===0&&
    d.centerMatches===true&&d.cornersClear===true&&d.drawReadbackVerified===true&&d.unresolvedSubmit===false),"native Vulkan oracle");
  const test=ordered[2].oracleSelfTest;
  require(test?.oracleSelfTestPassed===true&&test.negativeControlsRejected===17&&test.partialResultNotPromoted===true&&test.sourcePinsVerified===true,"native job self-test");
  return {archivedRecordsChecked:3,networkRuns:[expected[0][0],expected[1][0]],oneAppRequestReplyRoleVerified:true,completedRequestPackets:4,completedAckPackets:4,
    fullRoleSwapVerified:false,reverseSendDenialObserved:true,reverseDenialRootCauseVerified:false,
    nativeAppRun:expected[2][0],x86AppCpuVerified:true,x86AppVulkanVerified:true,offscreenDrawsVerified:2,
    arm64PackageIdentityVerified:true,nativeArm64RuntimeVerified:false,physicalPhonePairVerified:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkAppArchiveNegatives(records) {
  const cases=[
    ["record count",r=>r.pop()],
    ["record uniqueness",r=>r[1].run=r[0].run],
    ["archive identity",r=>r[2].job=0],
    ["scope",r=>r[2].aggregate.nativeArm64Verified=true],
    ["scope",r=>r[1].aggregate.sharedGameplayVerified=true],
    ["scope",r=>r[2].aggregate.physicalPhonePairVerified=true],
    ["runtime identity",r=>r[2].aggregate.runtimeDiagnostic.runtimeBannerVersion="wrong"],
    ["network summary boundary",r=>r[1].aggregate.appUidUdpVerified=true],
    ["readiness",r=>r[1].aggregate.readinessObservation.samples[2].stableCompletePair=false],
    ["direct admission",r=>r[1].aggregate.directions.bToA.admissionRoutes.b.gatewayPresent=true],
    ["first attempt observation boundary",r=>r[0].aggregate.noPortMappingsAfter=true],
    ["first failure",r=>r[0].aggregate.directions.aToB.client.sent=1],
    ["second attempt observation boundary",r=>r[1].aggregate.noPortMappingsAfter=false],
    ["one role assignment pass",r=>r[1].aggregate.directions.aToB.server.validReceived=3],
    ["one role assignment pass",r=>r[1].aggregate.directions.aToB.client.explicitWifiBound=0],
    ["reverse denial",r=>r[1].aggregate.directions.bToA.client.errorCategory="network_unreachable"],
    ["reverse denial",r=>r[1].aggregate.directions.bToA.client.sent=1],
    ["native summary boundary",r=>r[2].aggregate.arm64RuntimeAttempted=true],
    ["draw source pins",r=>r[2].aggregate.drawSourceBlobs["triangle.c"]="wrong"],
    ["separate ABI package identity",r=>r[2].aggregate.packageIdentity["arm64-v8a"].elfMachine=62],
    ["native process identity",r=>r[2].aggregate.application.nativePidMatches=false],
    ["native process identity",r=>r[2].aggregate.application.kernelArch="aarch64"],
    ["native CPU oracle",r=>r[2].aggregate.application.cpuGuestChecksum=0],
    ["native Vulkan oracle",r=>r[2].aggregate.application.draws.pop()],
    ["native Vulkan oracle",r=>r[2].aggregate.application.draws[1].otherPixels=1],
    ["native Vulkan oracle",r=>r[2].aggregate.application.draws[0].unresolvedSubmit=true],
    ["native job self-test",r=>r[2].oracleSelfTest.negativeControlsRejected=16]
  ];
  let rejected=0;
  for(const [reason,mutate] of cases){
    const copy=JSON.parse(JSON.stringify(records));mutate(copy);
    let error;try{verifyAppArchives(copy)}catch(e){error=e}
    if(error?.message!=="APP: "+reason)throw Error("APP negative control did not reject at expected boundary: "+reason);
    rejected++;
  }
  return rejected;
}

const appRecords=[47548109370,47548885907,47550974286].map(id=>JSON.parse(readFileSync(new URL("./evidence/"+id+".json",import.meta.url),"utf8")));
const appArchive=verifyAppArchives(appRecords);
const appNegatives=checkAppArchiveNegatives(appRecords);
// Batch 13/13a/13b: keep preboot failures, actual seed-layout evidence, and surface/composed display separate.
function verifySurfaceArchives(records) {
  const require=(c,m)=>{if(!c)throw Error("SURFACE: "+m)};
  const expected=[
    [47552960979,145776592596,"c106a082faf0f26357d85194a234e1ddf7c876cd"],
    [47553862879,145779429843,"cbc5ba7660a1319f705c32f312d7099b7b7d420a"],
    [47554897837,145782762008,"b5975bc2d591d97c375152b50d247a32631adf23"]];
  require(Array.isArray(records)&&records.length===3,"record count");
  const successFlags=["syntheticApkBuilt","syntheticApkInstalled","firstSurfaceVerified","firstComposedDisplayVerified","recreatedSurfaceVerified","recreatedComposedDisplayVerified","activityRecreationVerified","appResultObserved","probeCompleted"];
  const ordered=expected.map(([id,job,sha],i)=>{
    const hits=records.filter(r=>r.run===id);
    require(hits.length===1,"record uniqueness");
    const r=hits[0],a=r.aggregate;
    require(r.job===job&&r.sourceRevision===sha&&a?.run===String(id)&&a.sourceRevision===sha&&a.schema===1&&a.evidenceKind==="owned_single_x86_64_app_surface_recreate","archive identity");
    require(["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified","physicalPhonePairVerified","nativeArm64Verified","vulkanPresentationVerified","physicalDisplayVerified","screenshotsRetained"].every(k=>a[k]===false),"scope");
    require(successFlags.every(k=>a[k]===(i===2)),"runtime result summary");
    require(a.emulatorVersion==="37.3.10"&&a.accelerationUsable===true&&a.emulatorProvisionExitCode===0&&
      a.runtimeDiagnostic?.launcherElfMachine===62&&a.runtimeDiagnostic?.runtimeBannerVersion===a.emulatorVersion&&a.runtimeDiagnostic?.versionExitCode===0&&
      a.libpulseRepair?.attempted===true&&a.libpulseRepair?.installAttempted===true&&a.libpulseRepair?.verified===true&&
      a.runtimeDiagnostic?.libpulseCheck?.before?.status==="missing"&&a.runtimeDiagnostic?.libpulseCheck?.after?.status==="resolved","runtime identity");
    require(r.oracleSelfTest?.oracleSelfTestPassed===true&&r.oracleSelfTest?.negativeControlsRejected===33&&r.oracleSelfTest?.partialResultNotPromoted===true,"surface self-test");
    if(i<2)require(a.guestIdentity===undefined&&a.application===undefined&&a.instrumentationResultCode===undefined,"preboot observation boundary");
    if(i>0)require(r.inventorySelfTest?.inventoryOraclePassed===true&&r.inventorySelfTest?.noBundledRetry===true&&r.inventorySelfTest?.incompletePackageRejected===true&&r.inventorySelfTest?.missingPackageFailureStops===true&&r.inventorySelfTest?.rawSdkOutputRetained===false,"inventory self-test");
    return r;
  });
  const [first,second,third]=ordered.map(r=>r.aggregate);
  require(first.failureStage==="public_sdk"&&first.outcome==="sdk_provision_failed"&&first.publicSdkInstallExitCode===1&&first.publicSdkInventory===undefined,"bundled SDK failure");
  const platform="platforms;android-35",tools="build-tools;35.0.0",image="system-images;android-35;google_apis;x86_64";
  const empty=a=>Array.isArray(a)&&a.length===0;
  const present=(v,rev,jar,layout)=>v?.state==="present"&&v.metadataMatches===true&&v.revision?.join(",")===rev&&empty(v.missingRequiredFiles)&&empty(v.nonExecutableTools)&&v.platformJarReadable===jar&&v.initialDataLayout===layout;
  for(const [i,a] of [[0,second],[1,third]]){
    const inv=a.publicSdkInventory,p=inv?.packages;
    require(inv?.policy===["inventory_first_single_missing_package_no_retry","inventory_first_verified_initial_data_layout_no_retry"][i]&&inv.previousBundledInstallRepeated===false&&a.publicSdkInstallExitCode===undefined&&
      Object.keys(p??{}).sort().join(",")===[platform,tools,image].sort().join(","),"inventory policy");
    const layout=i===0?undefined:null;
    require(p[platform].install===null&&p[platform].after===null&&present(p[platform].before,"2,0,0",true,layout)&&
      p[tools].install===null&&p[tools].after===null&&present(p[tools].before,"35,0,0",null,layout),"existing SDK packages");
    const x=p[image];
    require(x.before?.state==="absent"&&x.before.metadataMatches===false&&x.before.revision===null&&
      x.before.initialDataLayout===layout&&x.install?.attempted===true&&x.install.exitCode===0&&empty(x.install.categories),"one missing image install");
  }
  const stopped=second.publicSdkInventory,old=stopped.packages[image].after;
  require(second.failureStage==="public_sdk_inventory"&&second.outcome==="sdk_inventory_admission_failed"&&stopped.outcome==="individual_missing_package_not_admitted"&&stopped.finalInventory===undefined&&
    old.state==="incomplete"&&old.metadataMatches===true&&old.revision?.join(",")==="9,0,0"&&old.missingRequiredFiles?.join(",")==="userdata.img"&&empty(old.nonExecutableTools)&&old.initialDataLayout===undefined,"old layout boundary");
  const admitted=third.publicSdkInventory,final=admitted.finalInventory;
  require(third.failureStage===undefined&&third.outcome==="surface_and_composed_display_recreation_verified"&&admitted.outcome==="existing_and_individually_verified_packages"&&
    Object.keys(final??{}).sort().join(",")===[platform,tools,image].sort().join(",")&&
    present(admitted.packages[image].after,"9,0,0",null,"official_empty_data_marker")&&
    present(final[image],"9,0,0",null,"official_empty_data_marker")&&present(final[platform],"2,0,0",true,null)&&present(final[tools],"35,0,0",null,null),"observed empty data layout");
  require(ordered[2].inventorySelfTest?.initialDataLayoutOraclePassed===true&&ordered[2].inventorySelfTest?.missingOrAmbiguousDataRejected===true,"layout oracle");
  const g=third.guestIdentity,app=third.application;
  require(g?.abi==="x86_64"&&g.kernel==="x86_64"&&g.api===35&&g.bootRuntimeMatches===true&&app?.appUidVerified===true&&app.process64Bit===true&&app.primaryAbi==="x86_64"&&app.kernelArch==="x86_64","guest and app identity");
  require(app.boundary==="complete"&&app.outcome==="pass"&&third.instrumentationResultCode===-1&&app.activityCreations===2&&
    ["recreateRequested","oldActivityPaused","oldActivityDestroyed","oldSurfaceDestroyed","oldStateSaved","newActivityDistinct","newSurfaceViewDistinct","restoredTokenVerified"].every(k=>app[k]===true),"activity recreation");
  require(Array.isArray(app.phases)&&app.phases.length===2,"phase count");
  const measured=[[912,1752,4,930,2128],[912,1626,1,59,137]];
  for(const [i,p] of app.phases.entries()){
    require(p.generation===i+1&&p.stateRestored===(i===1)&&p.surfaceCreatedCount===1&&p.surfaceDestroyedCount===0&&p.postedFrames===1&&p.drawError===false&&p.resumedFocused===true&&p.geometryStable===true,"generation and geometry");
    require(p.copyAttempts===1&&p.copyResult===0&&p.surfaceMatchPoints===36&&p.surfaceOtherPalettePoints===0&&p.surfaceVerified===true,"surface oracle");
    require(p.displayMatchPoints===36&&p.displayOtherPalettePoints===0&&p.displayVerified===true,"composed display oracle");
    const [width,height,samples,surfaceMs,displayMs]=measured[i];
    require(p.viewWidth===width&&p.viewHeight===height&&p.displaySamples===samples&&p.postToSurfaceObservedMs===surfaceMs&&p.postToDisplayObservedMs===displayMs&&displayMs>=surfaceMs,"archived observation measurements");
  }
  return {archivedRecordsChecked:3,prebootBlockerRuns:[expected[0][0],expected[1][0]],failedBundledInstallCauseKnown:false,priorPackageCorruptionVerified:false,oldLayoutMarkerPresenceKnown:false,
    observedOfficialEmptyDataMarker:true,surfaceRun:expected[2][0],x86AppSurfaceVerified:true,x86ComposedDisplayVerified:true,activityRecreationVerified:true,matchedSamplePoints:144,otherPaletteSamplePoints:0,
    postToSurfaceObservedMs:app.phases.map(p=>p.postToSurfaceObservedMs),postToDisplayObservedMs:app.phases.map(p=>p.postToDisplayObservedMs),
    actualPresentationTimestampMeasured:false,vulkanPresentationVerified:false,physicalDisplayVerified:false,nativeArm64RuntimeVerified:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkSurfaceArchiveNegatives(records) {
  const cases=[
    ["record count",r=>r.pop()],
    ["record uniqueness",r=>r[1].run=r[0].run],
    ["archive identity",r=>r[2].job=0],
    ["scope",r=>r[2].aggregate.vulkanPresentationVerified=true],
    ["scope",r=>r[2].aggregate.nativeArm64Verified=true],
    ["scope",r=>r[2].aggregate.screenshotsRetained=true],
    ["scope",r=>r[2].aggregate.physicalDisplayVerified=true],
    ["runtime result summary",r=>r[1].aggregate.syntheticApkBuilt=true],
    ["runtime result summary",r=>r[2].aggregate.recreatedComposedDisplayVerified=false],
    ["runtime identity",r=>r[2].aggregate.runtimeDiagnostic.runtimeBannerVersion="wrong"],
    ["surface self-test",r=>r[2].oracleSelfTest.negativeControlsRejected=32],
    ["preboot observation boundary",r=>r[0].aggregate.guestIdentity={}],
    ["inventory self-test",r=>r[1].inventorySelfTest.noBundledRetry=false],
    ["bundled SDK failure",r=>r[0].aggregate.publicSdkInstallExitCode=0],
    ["inventory policy",r=>r[2].aggregate.publicSdkInventory.previousBundledInstallRepeated=true],
    ["existing SDK packages",r=>r[2].aggregate.publicSdkInventory.packages["platforms;android-35"].install={attempted:true}],
    ["one missing image install",r=>r[2].aggregate.publicSdkInventory.packages["system-images;android-35;google_apis;x86_64"].install.exitCode=1],
    ["old layout boundary",r=>r[1].aggregate.publicSdkInventory.packages["system-images;android-35;google_apis;x86_64"].after.initialDataLayout="official_empty_data_marker"],
    ["observed empty data layout",r=>r[2].aggregate.publicSdkInventory.finalInventory["system-images;android-35;google_apis;x86_64"].initialDataLayout="userdata_image"],
    ["layout oracle",r=>r[2].inventorySelfTest.missingOrAmbiguousDataRejected=false],
    ["guest and app identity",r=>r[2].aggregate.application.primaryAbi="arm64-v8a"],
    ["activity recreation",r=>r[2].aggregate.application.oldSurfaceDestroyed=false],
    ["activity recreation",r=>r[2].aggregate.application.restoredTokenVerified=false],
    ["phase count",r=>r[2].aggregate.application.phases.pop()],
    ["generation and geometry",r=>r[2].aggregate.application.phases[1].generation=1],
    ["surface oracle",r=>r[2].aggregate.application.phases[1].surfaceMatchPoints=35],
    ["composed display oracle",r=>r[2].aggregate.application.phases[1].displayOtherPalettePoints=1],
    ["archived observation measurements",r=>r[2].aggregate.application.phases[0].postToDisplayObservedMs=1]
  ];
  let rejected=0;
  for(const [reason,mutate] of cases){
    const copy=JSON.parse(JSON.stringify(records));mutate(copy);
    let error;try{verifySurfaceArchives(copy)}catch(e){error=e}
    if(error?.message!=="SURFACE: "+reason)throw Error("SURFACE negative control did not reject at expected boundary: "+reason);
    rejected++;
  }
  return rejected;
}

const surfaceRecords=[47552960979,47553862879,47554897837].map(id=>JSON.parse(readFileSync(new URL("./evidence/"+id+".json",import.meta.url),"utf8")));
const surfaceArchive=verifySurfaceArchives(surfaceRecords);
const surfaceNegatives=checkSurfaceArchiveNegatives(surfaceRecords);
// Batch 14: verify composed Vulkan WSI evidence without implying teardown or recreation.
function verifyPresentArchive(record) {
  const require=(c,m)=>{if(!c)throw Error("PRESENT: "+m)};
  const id=47556939976,job=145789262298,sha="26d76d6ce036273993220d6b26189af340b5119c",a=record?.aggregate;
  require(record?.run===id&&record.job===job&&record.sourceRevision===sha&&a?.run===String(id)&&a.sourceRevision===sha&&a.schema===1&&a.evidenceKind==="owned_single_x86_64_app_vulkan_swapchain","archive identity");
  require(["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified","physicalPhonePairVerified","nativeArm64Verified","physicalDisplayVerified","screenshotsRetained","activityRecreationAttempted","presentResourceTeardownVerified"].every(k=>a[k]===false),"scope");
  require(["syntheticApkBuilt","syntheticApkInstalled","swapchainReady","appResultObserved","vulkanPresentationVerified","probeCompleted"].every(k=>a[k]===true)&&a.presentPathFrames===2&&a.composedFrames===2&&a.instrumentationResultCode===-1&&a.failureStage===undefined&&a.outcome==="app_vulkan_swapchain_composed_frames_verified","result summary");
  require(a.emulatorVersion==="37.3.10"&&a.accelerationUsable===true&&a.emulatorProvisionExitCode===0&&
    a.runtimeDiagnostic?.launcherElfMachine===62&&a.runtimeDiagnostic?.runtimeBannerVersion===a.emulatorVersion&&a.runtimeDiagnostic?.versionExitCode===0&&
    a.libpulseRepair?.attempted===true&&a.libpulseRepair?.installAttempted===true&&a.libpulseRepair?.verified===true&&
    a.runtimeDiagnostic?.libpulseCheck?.before?.status==="missing"&&a.runtimeDiagnostic?.libpulseCheck?.after?.status==="resolved","runtime identity");
  const t=record.oracleSelfTest,i=record.inventorySelfTest;
  require(t?.oracleSelfTestPassed===true&&t.negativeControlsRejected===34&&t.presentWithoutDisplayNotPromoted===true,"present self-test");
  require(i?.inventoryOraclePassed===true&&i.noBundledRetry===true&&i.incompletePackageRejected===true&&i.missingPackageFailureStops===true&&i.rawSdkOutputRetained===false&&i.initialDataLayoutOraclePassed===true&&i.missingOrAmbiguousDataRejected===true,"inventory self-test");
  const platform="platforms;android-35",tools="build-tools;35.0.0",image="system-images;android-35;google_apis;x86_64";
  const inv=a.publicSdkInventory,p=inv?.packages,fin=inv?.finalInventory;
  const empty=x=>Array.isArray(x)&&x.length===0;
  const present=(v,rev,jar,layout)=>v?.state==="present"&&v.metadataMatches===true&&v.revision?.join(",")===rev&&empty(v.missingRequiredFiles)&&empty(v.nonExecutableTools)&&v.platformJarReadable===jar&&v.initialDataLayout===layout;
  require(inv?.policy==="inventory_first_verified_initial_data_layout_no_retry"&&inv.previousBundledInstallRepeated===false&&inv.outcome==="existing_and_individually_verified_packages"&&a.publicSdkInstallExitCode===undefined&&
    [p,fin].every(x=>Object.keys(x??{}).sort().join(",")===[platform,tools,image].sort().join(",")),"SDK admission policy");
  require(p[platform].install===null&&p[platform].after===null&&present(p[platform].before,"2,0,0",true,null)&&present(fin[platform],"2,0,0",true,null)&&
    p[tools].install===null&&p[tools].after===null&&present(p[tools].before,"35,0,0",null,null)&&present(fin[tools],"35,0,0",null,null),"existing SDK packages");
  const x=p[image];
  require(x.before?.state==="absent"&&x.before.metadataMatches===false&&x.before.revision===null&&x.before.initialDataLayout===null&&x.install?.attempted===true&&x.install.exitCode===0&&empty(x.install.categories)&&
    present(x.after,"9,0,0",null,"official_empty_data_marker")&&present(fin[image],"9,0,0",null,"official_empty_data_marker"),"system image admission");
  const ndk=a.ndkInventory;
  require(ndk?.before?.state==="absent"&&ndk.before.revisionMatches===false&&ndk.before.compilerExecutable===false&&ndk.install?.attempted===true&&ndk.install.exitCode===0&&empty(ndk.install.categories)&&ndk.after?.state==="present"&&ndk.after.revisionMatches===true&&ndk.after.compilerExecutable===true,"NDK admission");
  const pkg=a.packageIdentity;
  require(pkg?.elfMachine===62&&pkg.elfClassBits===64&&pkg.elfType===3&&pkg.nativeLibraryEntries===1&&[pkg.librarySha256,pkg.apkSha256].every(x=>typeof x==="string"&&/^[0-9a-f]{64}$/.test(x)),"APK and native identity");
  const g=a.guestIdentity,app=a.application;
  require(g?.abi==="x86_64"&&g.kernel==="x86_64"&&g.api===35&&g.bootRuntimeMatches===true&&app?.appUidVerified===true&&app.process64Bit===true&&app.primaryAbi==="x86_64"&&app.kernelArch==="x86_64"&&app.libraryLoaded===true,"guest and app identity");
  require(app.boundary==="complete"&&app.outcome==="pass"&&app.stableInitialSurface===true&&app.sameSurfaceBothFrames===true&&app.initialSurfaceChanges===1&&app.viewWidth===912&&app.viewHeight===1752,"surface identity");
  const v=app.nativeInit;
  require(v?.stage==="ready"&&v.vkResult===0&&v.ready===true&&v.nativeMachine===62&&v.pointerBytes===8&&v.nativeUidMatches===true&&v.nativePidMatches===true&&v.windowOwned===true&&v.graphicsPresentQueue===true,"native window and process identity");
  require(v.windowWidth===app.viewWidth&&v.extentWidth===app.viewWidth&&v.windowHeight===app.viewHeight&&v.extentHeight===app.viewHeight&&v.apiVersion===4206592&&v.format===37&&v.colorSpace===0&&v.fifo===true&&v.compositeAlpha===8&&v.imageCount===4,"swapchain identity");
  require(Array.isArray(app.frames)&&app.frames.length===2,"frame count");
  for(const [j,f] of app.frames.entries()){
    require(f.frame===j+1&&f.stage==="complete"&&f.imageIndex===j&&f.imageIndex<v.imageCount,"frame identity");
    require(f.vkResult===0&&f.acquireResult===0&&f.commandsRecorded===true&&f.submitResult===0&&f.presentResult===0&&f.perSwapchainResult===0&&f.submitFenceResult===0&&f.presentPathComplete===true,"present path");
    require(f.displaySamples===1&&f.displayMatchPoints===36&&f.otherPalettePoints===0&&f.displayVerified===true&&f.stableSurface===true,"composed display");
    require(f.postNativeReturnToObservedMs===[205,94][j],"observation time");
  }
  return {archivedRecordsChecked:1,run:id,x86VulkanSwapchainVerified:true,presentPathFrames:2,composedFrames:2,matchedSamplePoints:72,otherPaletteSamplePoints:0,swapchainImageCount:4,postNativeReturnToObservedMs:app.frames.map(f=>f.postNativeReturnToObservedMs),
    actualPresentationTimestampMeasured:false,presentResourceTeardownVerified:false,swapchainRecreationVerified:false,shaderGeometryPresentationVerified:false,physicalDisplayVerified:false,nativeArm64RuntimeVerified:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkPresentArchiveNegatives(record) {
  const cases=[
    ["archive identity",r=>r.job=0],
    ["scope",r=>r.aggregate.nativeArm64Verified=true],
    ["scope",r=>r.aggregate.presentResourceTeardownVerified=true],
    ["scope",r=>r.aggregate.activityRecreationAttempted=true],
    ["scope",r=>r.aggregate.sharedGameplayVerified=true],
    ["scope",r=>r.aggregate.screenshotsRetained=true],
    ["scope",r=>r.aggregate.physicalDisplayVerified=true],
    ["result summary",r=>r.aggregate.composedFrames=1],
    ["result summary",r=>r.aggregate.vulkanPresentationVerified=false],
    ["runtime identity",r=>r.aggregate.runtimeDiagnostic.runtimeBannerVersion="wrong"],
    ["present self-test",r=>r.oracleSelfTest.presentWithoutDisplayNotPromoted=false],
    ["inventory self-test",r=>r.inventorySelfTest.noBundledRetry=false],
    ["SDK admission policy",r=>r.aggregate.publicSdkInventory.previousBundledInstallRepeated=true],
    ["existing SDK packages",r=>r.aggregate.publicSdkInventory.packages["platforms;android-35"].install={attempted:true}],
    ["system image admission",r=>r.aggregate.publicSdkInventory.finalInventory["system-images;android-35;google_apis;x86_64"].initialDataLayout="userdata_image"],
    ["NDK admission",r=>r.aggregate.ndkInventory.after.revisionMatches=false],
    ["APK and native identity",r=>r.aggregate.packageIdentity.elfMachine=183],
    ["APK and native identity",r=>r.aggregate.packageIdentity.apkSha256="unverified"],
    ["guest and app identity",r=>r.aggregate.application.process64Bit=false],
    ["surface identity",r=>r.aggregate.application.sameSurfaceBothFrames=false],
    ["native window and process identity",r=>r.aggregate.application.nativeInit.nativePidMatches=false],
    ["native window and process identity",r=>r.aggregate.application.nativeInit.graphicsPresentQueue=false],
    ["swapchain identity",r=>r.aggregate.application.nativeInit.extentWidth=911],
    ["swapchain identity",r=>r.aggregate.application.nativeInit.imageCount=1],
    ["frame count",r=>r.aggregate.application.frames.pop()],
    ["frame identity",r=>r.aggregate.application.frames[1].imageIndex=4],
    ["present path",r=>r.aggregate.application.frames[1].presentResult=1000001003],
    ["present path",r=>r.aggregate.application.frames[1].perSwapchainResult=-1000001004],
    ["present path",r=>r.aggregate.application.frames[0].submitFenceResult=2],
    ["composed display",r=>r.aggregate.application.frames[1].displayVerified=false],
    ["composed display",r=>r.aggregate.application.frames[1].otherPalettePoints=1],
    ["composed display",r=>r.aggregate.application.frames[0].displayMatchPoints=35],
    ["observation time",r=>r.aggregate.application.frames[0].postNativeReturnToObservedMs=0]
  ];
  let rejected=0;
  for(const [reason,mutate] of cases){
    const copy=JSON.parse(JSON.stringify(record));mutate(copy);
    let error;try{verifyPresentArchive(copy)}catch(e){error=e}
    if(error?.message!=="PRESENT: "+reason)throw Error("PRESENT negative control did not reject at expected boundary: "+reason);
    rejected++;
  }
  return rejected;
}

const presentRecord=JSON.parse(readFileSync(new URL("./evidence/47556939976.json",import.meta.url),"utf8"));
const presentArchive=verifyPresentArchive(presentRecord);
const presentNegatives=checkPresentArchiveNegatives(presentRecord);
// Batch 15: verify EXT feature admission and both fences before each ordered retirement.
function verifyRetireArchive(record) {
  const require=(c,m)=>{if(!c)throw Error("RETIRE: "+m)};
  const id=47558931280,job=145795460281,sha="ca354d06c53971a500a0dee9456c0fac9c1991c2",a=record?.aggregate;
  require(record?.run===id&&record.job===job&&record.sourceRevision===sha&&a?.run===String(id)&&a.sourceRevision===sha&&a.schema===1&&a.evidenceKind==="owned_single_x86_64_app_vulkan_present_retirement","archive identity");
  require(["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified","physicalPhonePairVerified","nativeArm64Verified","physicalDisplayVerified","screenshotsRetained"].every(k=>a[k]===false),"scope");
  require(["syntheticApkBuilt","syntheticApkInstalled","activityRecreationAttempted","freshSurfaceVerified","presentResourceTeardownVerified","swapchainRecreationVerified","maintenanceFeatureEnabled","appResultObserved","vulkanPresentationVerified","probeCompleted"].every(k=>a[k]===true)&&["admittedGenerations","presentPathFrames","composedFrames","retiredGenerations"].every(k=>a[k]===2)&&a.instrumentationResultCode===-1&&a.failureStage===undefined&&a.outcome==="explicit_present_fence_retirement_and_recreation_verified","result summary");
  require(a.emulatorVersion==="37.3.10"&&a.accelerationUsable===true&&a.emulatorProvisionExitCode===0&&
    a.runtimeDiagnostic?.launcherElfMachine===62&&a.runtimeDiagnostic?.runtimeBannerVersion===a.emulatorVersion&&a.runtimeDiagnostic?.versionExitCode===0&&
    a.libpulseRepair?.attempted===true&&a.libpulseRepair?.installAttempted===true&&a.libpulseRepair?.verified===true&&
    a.runtimeDiagnostic?.libpulseCheck?.before?.status==="missing"&&a.runtimeDiagnostic?.libpulseCheck?.after?.status==="resolved","runtime identity");
  const t=record.oracleSelfTest,i=record.inventorySelfTest;
  require(t?.oracleSelfTestPassed===true&&t.negativeControlsRejected===38&&t.unsupportedFeatureNotPromoted===true&&t.unresolvedPresentNotRetired===true,"retirement self-test");
  require(i?.inventoryOraclePassed===true&&i.noBundledRetry===true&&i.incompletePackageRejected===true&&i.missingPackageFailureStops===true&&i.rawSdkOutputRetained===false&&i.initialDataLayoutOraclePassed===true&&i.missingOrAmbiguousDataRejected===true,"inventory self-test");
  const platform="platforms;android-35",tools="build-tools;35.0.0",image="system-images;android-35;google_apis;x86_64";
  const inv=a.publicSdkInventory,p=inv?.packages,fin=inv?.finalInventory;
  const empty=x=>Array.isArray(x)&&x.length===0;
  const present=(v,rev,jar,layout)=>v?.state==="present"&&v.metadataMatches===true&&v.revision?.join(",")===rev&&empty(v.missingRequiredFiles)&&empty(v.nonExecutableTools)&&v.platformJarReadable===jar&&v.initialDataLayout===layout;
  require(inv?.policy==="inventory_first_verified_initial_data_layout_no_retry"&&inv.previousBundledInstallRepeated===false&&inv.outcome==="existing_and_individually_verified_packages"&&a.publicSdkInstallExitCode===undefined&&
    [p,fin].every(x=>Object.keys(x??{}).sort().join(",")===[platform,tools,image].sort().join(",")),"SDK admission policy");
  require(p[platform].install===null&&p[platform].after===null&&present(p[platform].before,"2,0,0",true,null)&&present(fin[platform],"2,0,0",true,null)&&
    p[tools].install===null&&p[tools].after===null&&present(p[tools].before,"35,0,0",null,null)&&present(fin[tools],"35,0,0",null,null),"existing SDK packages");
  const x=p[image];
  require(x.before?.state==="absent"&&x.before.metadataMatches===false&&x.before.revision===null&&x.before.initialDataLayout===null&&x.install?.attempted===true&&x.install.exitCode===0&&empty(x.install.categories)&&
    present(x.after,"9,0,0",null,"official_empty_data_marker")&&present(fin[image],"9,0,0",null,"official_empty_data_marker"),"system image admission");
  const ndk=a.ndkInventory;
  require(ndk?.before?.state==="absent"&&ndk.before.revisionMatches===false&&ndk.before.compilerExecutable===false&&ndk.install?.attempted===true&&ndk.install.exitCode===0&&empty(ndk.install.categories)&&ndk.after?.state==="present"&&ndk.after.revisionMatches===true&&ndk.after.compilerExecutable===true,"NDK admission");
  const pkg=a.packageIdentity;
  require(pkg?.elfMachine===62&&pkg.elfClassBits===64&&pkg.elfType===3&&pkg.nativeLibraryEntries===1&&[pkg.librarySha256,pkg.apkSha256].every(x=>typeof x==="string"&&/^[0-9a-f]{64}$/.test(x)),"APK and native identity");
  const g=a.guestIdentity,app=a.application;
  require(g?.abi==="x86_64"&&g.kernel==="x86_64"&&g.api===35&&g.bootRuntimeMatches===true&&app?.appUidVerified===true&&app.process64Bit===true&&app.primaryAbi==="x86_64"&&app.kernelArch==="x86_64"&&app.libraryLoaded===true,"guest and app identity");
  require(app.boundary==="complete"&&app.outcome==="pass"&&app.activityCreations===2&&["recreateRequested","oldActivityRetired","oldActivityDestroyed","oldSurfaceDestroyed","newActivityDistinct","newSurfaceDistinct","newViewDistinct"].every(k=>app[k]===true),"fresh surface lifecycle");
  require(Array.isArray(app.generations)&&app.generations.length===2,"generation count");
  for(const [j,g] of app.generations.entries()){
    require(g.generation===j+1&&g.viewWidth===912&&g.viewHeight===[1752,1626][j]&&g.surfaceChanges===1,"generation identity");
    const v=g.nativeInit;
    require(v?.generation===g.generation&&v.stage==="ready"&&v.vkResult===0&&v.ready===true&&v.nativeMachine===62&&v.pointerBytes===8&&v.nativeUidMatches===true&&v.nativePidMatches===true&&v.windowOwned===true&&v.graphicsPresentQueue===true,"native window and process identity");
    require(v.loaderApiVersion===4206592&&v.apiVersion===4206592&&["instanceExtensionsObserved","surfaceCapabilities2","surfaceMaintenanceExt","deviceExtensionsObserved","swapchainExt","swapchainMaintenanceExt","featureObserved","featureSupported","featureEnabled"].every(k=>v[k]===true),"EXT maintenance admission");
    require(v.windowWidth===g.viewWidth&&v.extentWidth===g.viewWidth&&v.windowHeight===g.viewHeight&&v.extentHeight===g.viewHeight&&v.format===37&&v.colorSpace===0&&v.fifo===true&&v.compositeAlpha===8&&v.imageCount===4,"swapchain identity");
    const f=g.frame;
    require(f?.frame===g.generation&&f.stage==="complete"&&f.imageIndex===0&&f.imageIndex<v.imageCount,"frame identity");
    require(f.vkResult===0&&f.acquireResult===0&&f.commandsRecorded===true&&f.submitResult===0&&f.presentResult===0&&f.perSwapchainResult===0&&f.presentPathComplete===true,"present path");
    require(f.submitFenceResult===0&&f.presentFenceResult===0,"both fence waits");
    require(f.displaySamples===2&&f.displayMatchPoints===36&&f.otherPalettePoints===0&&f.displayVerified===true&&f.stableSurface===true,"composed display");
    require(f.postNativeReturnToObservedMs===[1008,429][j],"observation time");
    const q=g.retirement;
    require(q?.generation===g.generation&&q.stage==="retired"&&q.submitFenceStatus===0&&q.presentFenceStatus===0,"retirement fence recheck");
    require(q.destroyCallsReturned===true&&q.windowReferenceReleased===true&&q.retired===true,"resource retirement");
  }
  return {archivedRecordsChecked:1,run:id,x86ExtPresentFenceVerified:true,admittedGenerations:2,composedFrames:2,matchedSamplePoints:72,otherPaletteSamplePoints:0,retiredGenerations:2,orderedFreshSurfaceRecreationVerified:true,postNativeReturnToObservedMs:app.generations.map(g=>g.frame.postNativeReturnToObservedMs),actualPresentationTimestampMeasured:false,generalLeakFreedomVerified:false,concurrentLifecycleStressVerified:false,physicalDisplayVerified:false,nativeArm64RuntimeVerified:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkRetireArchiveNegatives(record) {
  const cases=[
    ["archive identity",r=>r.job=0],
    ["scope",r=>r.aggregate.nativeArm64Verified=true],
    ["scope",r=>r.aggregate.sharedGameplayVerified=true],
    ["scope",r=>r.aggregate.physicalPhonePairVerified=true],
    ["scope",r=>r.aggregate.screenshotsRetained=true],
    ["result summary",r=>r.aggregate.retiredGenerations=1],
    ["result summary",r=>r.aggregate.swapchainRecreationVerified=false],
    ["runtime identity",r=>r.aggregate.runtimeDiagnostic.runtimeBannerVersion="wrong"],
    ["retirement self-test",r=>r.oracleSelfTest.unresolvedPresentNotRetired=false],
    ["retirement self-test",r=>r.oracleSelfTest.unsupportedFeatureNotPromoted=false],
    ["inventory self-test",r=>r.inventorySelfTest.initialDataLayoutOraclePassed=false],
    ["SDK admission policy",r=>r.aggregate.publicSdkInventory.previousBundledInstallRepeated=true],
    ["existing SDK packages",r=>r.aggregate.publicSdkInventory.packages["build-tools;35.0.0"].install={attempted:true}],
    ["system image admission",r=>r.aggregate.publicSdkInventory.finalInventory["system-images;android-35;google_apis;x86_64"].initialDataLayout="userdata_image"],
    ["NDK admission",r=>r.aggregate.ndkInventory.after.compilerExecutable=false],
    ["APK and native identity",r=>r.aggregate.packageIdentity.elfMachine=183],
    ["guest and app identity",r=>r.aggregate.application.primaryAbi="arm64-v8a"],
    ["fresh surface lifecycle",r=>r.aggregate.application.oldSurfaceDestroyed=false],
    ["fresh surface lifecycle",r=>r.aggregate.application.newSurfaceDistinct=false],
    ["generation count",r=>r.aggregate.application.generations.pop()],
    ["generation identity",r=>r.aggregate.application.generations[1].generation=1],
    ["native window and process identity",r=>r.aggregate.application.generations[0].nativeInit.nativePidMatches=false],
    ["EXT maintenance admission",r=>r.aggregate.application.generations[0].nativeInit.surfaceMaintenanceExt=false],
    ["EXT maintenance admission",r=>r.aggregate.application.generations[1].nativeInit.swapchainMaintenanceExt=false],
    ["EXT maintenance admission",r=>r.aggregate.application.generations[1].nativeInit.featureObserved=false],
    ["EXT maintenance admission",r=>r.aggregate.application.generations[1].nativeInit.featureEnabled=false],
    ["swapchain identity",r=>r.aggregate.application.generations[1].nativeInit.extentHeight=1752],
    ["frame identity",r=>r.aggregate.application.generations[1].frame.frame=1],
    ["present path",r=>r.aggregate.application.generations[0].frame.presentResult=1000001003],
    ["both fence waits",r=>r.aggregate.application.generations[0].frame.submitFenceResult=2],
    ["both fence waits",r=>r.aggregate.application.generations[0].frame.presentFenceResult=2],
    ["composed display",r=>r.aggregate.application.generations[1].frame.displayMatchPoints=35],
    ["composed display",r=>r.aggregate.application.generations[1].frame.otherPalettePoints=1],
    ["observation time",r=>r.aggregate.application.generations[0].frame.postNativeReturnToObservedMs=0],
    ["retirement fence recheck",r=>r.aggregate.application.generations[0].retirement.presentFenceStatus=1],
    ["retirement fence recheck",r=>r.aggregate.application.generations[1].retirement.submitFenceStatus=1],
    ["resource retirement",r=>r.aggregate.application.generations[0].retirement.destroyCallsReturned=false],
    ["resource retirement",r=>r.aggregate.application.generations[0].retirement.windowReferenceReleased=false],
    ["resource retirement",r=>r.aggregate.application.generations[1].retirement.retired=false]
  ];
  let rejected=0;
  for(const [reason,mutate] of cases){
    const copy=JSON.parse(JSON.stringify(record));mutate(copy);
    let error;try{verifyRetireArchive(copy)}catch(e){error=e}
    if(error?.message!=="RETIRE: "+reason)throw Error("RETIRE negative control did not reject at expected boundary: "+reason);
    rejected++;
  }
  return rejected;
}

const retireRecord=JSON.parse(readFileSync(new URL("./evidence/47558931280.json",import.meta.url),"utf8"));
const retireArchive=verifyRetireArchive(retireRecord);
const retireNegatives=checkRetireArchiveNegatives(retireRecord);
// Batch 16/16a: distinguish the failed positional CANCEL contract from the corrected measured result.
function verifyTouchArchives(records) {
  const require=(c,m)=>{if(!c)throw Error("TOUCH: "+m)};
  const expected=[[47561733669,145804317400,"ea6fd4338cfa0e80c3bf430b77102c74a5dcd192"],[47562567573,145806981771,"c77f1126e0d5b231cf6a8b240abe9748e17dbbe9"]];
  const keys=["step","action","changedId","indexOf3","indexOf9","beforeMask","eventMask","afterMask"];
  const tuples=[[1,0,3,0,-1,0,1,1],[2,5,9,0,1,1,3,3],[3,2,-1,0,1,3,3,3],[4,6,3,0,1,3,3,2],[5,2,-1,-1,0,2,2,2],[6,1,9,-1,0,2,2,0],[7,0,9,-1,0,0,2,2],[8,5,3,1,0,2,3,3],[9,2,-1,1,0,3,3,3],[10,3,-1,1,0,3,3,0],[11,0,3,0,-1,0,1,1],[12,1,3,0,-1,1,1,0]];
  const checkpoints=[[0,0],[3,3],[4,2],[6,0],[9,3],[10,0],[11,1],[12,0]];
  const samples=[[2,1,3,2,2],[4,2,2,1,1,2,2,1]];
  require(Array.isArray(records)&&records.length===2,"record count");
  const ordered=expected.map(([id,job,sha],i)=>{
    const hits=records.filter(r=>r.run===id);require(hits.length===1,"record uniqueness");
    const r=hits[0],a=r.aggregate,pass=i===1;
    require(r.job===job&&r.sourceRevision===sha&&a?.run===String(id)&&a.sourceRevision===sha&&a.schema===i+1&&a.evidenceKind==="owned_single_x86_64_app_multitouch","archive identity");
    require(["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified","physicalPhonePairVerified","nativeArm64Verified","physicalDisplayVerified","physicalTouchVerified","gameInputInjected","vulkanPresentationVerified","screenshotsRetained"].every(k=>a[k]===false),"scope");
    require(["syntheticApkBuilt","syntheticApkInstalled","normalMultiTouchVerified","pointerIndexShiftVerified","appResultObserved"].every(k=>a[k]===true)&&["cancelClearedVerified","freshGestureVerified","multiTouchDispatchVerified","probeCompleted"].every(k=>a[k]===pass)&&a.displayCheckpointsVerified===(pass?8:5)&&a.instrumentationResultCode===(pass?-1:0),"result summary");
    require(pass?(a.failureStage===undefined&&a.outcome==="owned_app_multitouch_and_cancel_reset_display_verified"):(a.failureStage==="multitouch_instrumentation"&&a.outcome==="multitouch_dispatch_oracle_failed"),"run boundary");
    require(a.emulatorVersion==="37.3.10"&&a.accelerationUsable===true&&a.emulatorProvisionExitCode===0&&a.runtimeDiagnostic?.launcherElfMachine===62&&a.runtimeDiagnostic?.runtimeBannerVersion===a.emulatorVersion&&a.runtimeDiagnostic?.versionExitCode===0&&a.libpulseRepair?.attempted===true&&a.libpulseRepair?.installAttempted===true&&a.libpulseRepair?.verified===true&&a.runtimeDiagnostic?.libpulseCheck?.before?.status==="missing"&&a.runtimeDiagnostic?.libpulseCheck?.after?.status==="resolved","runtime identity");
    const t=r.oracleSelfTest,s=r.inventorySelfTest;
    require(t?.oracleSelfTestPassed===true&&t.negativeControlsRejected===(pass?43:35)&&t.cancelWithoutFreshGestureNotPromoted===true&&t.inputWithoutDisplayNotPromoted===true,"touch self-test");
    require(pass?(t.cancelCoordinateMismatchReportedNotRequired===true&&t.positionalCoordinateMismatchRejected===true):(t.cancelCoordinateMismatchReportedNotRequired===undefined&&t.positionalCoordinateMismatchRejected===undefined),"coordinate self-test policy");
    require(s?.inventoryOraclePassed===true&&s.noBundledRetry===true&&s.incompletePackageRejected===true&&s.missingPackageFailureStops===true&&s.rawSdkOutputRetained===false&&s.initialDataLayoutOraclePassed===true&&s.missingOrAmbiguousDataRejected===true,"inventory self-test");
    const platform="platforms;android-35",tools="build-tools;35.0.0",image="system-images;android-35;google_apis;x86_64";
    const inv=a.publicSdkInventory,p=inv?.packages,fin=inv?.finalInventory;
    const empty=x=>Array.isArray(x)&&x.length===0;
    const present=(v,rev,jar,layout)=>v?.state==="present"&&v.metadataMatches===true&&v.revision?.join(",")===rev&&empty(v.missingRequiredFiles)&&empty(v.nonExecutableTools)&&v.platformJarReadable===jar&&v.initialDataLayout===layout;
    require(inv?.policy==="inventory_first_verified_initial_data_layout_no_retry"&&inv.previousBundledInstallRepeated===false&&inv.outcome==="existing_and_individually_verified_packages"&&a.publicSdkInstallExitCode===undefined&&[p,fin].every(x=>Object.keys(x??{}).sort().join(",")===[platform,tools,image].sort().join(",")),"SDK admission policy");
    require(p[platform].install===null&&p[platform].after===null&&present(p[platform].before,"2,0,0",true,null)&&present(fin[platform],"2,0,0",true,null)&&p[tools].install===null&&p[tools].after===null&&present(p[tools].before,"35,0,0",null,null)&&present(fin[tools],"35,0,0",null,null),"existing SDK packages");
    const x=p[image];
    require(x.before?.state==="absent"&&x.before.metadataMatches===false&&x.before.revision===null&&x.before.initialDataLayout===null&&x.install?.attempted===true&&x.install.exitCode===0&&empty(x.install.categories)&&present(x.after,"9,0,0",null,"official_empty_data_marker")&&present(fin[image],"9,0,0",null,"official_empty_data_marker"),"system image admission");
    const g=a.guestIdentity,app=a.application;
    require(g?.abi==="x86_64"&&g.kernel==="x86_64"&&g.api===35&&g.bootRuntimeMatches===true&&app?.appUidVerified===true&&app.process64Bit===true&&app.primaryAbi==="x86_64"&&app.kernelArch==="x86_64"&&app.stableOwnedView===true&&app.viewWidth===912&&app.viewHeight===1752,"owned view identity");
    require(app.injectionAttempts===(pass?12:10)&&app.injectionCallsReturned===app.injectionAttempts&&app.acceptedEvents===(pass?12:9)&&app.rejectedEvents===(pass?0:1)&&app.firstReject===(pass?"none":"coordinates")&&app.activeMask===(pass?0:3)&&app.boundary===(pass?"complete":"input_dispatch")&&app.outcome===(pass?"pass":"input_unverified"),"dispatch boundary");
    require(Array.isArray(app.events)&&app.events.length===app.acceptedEvents,"event count");
    require(pass?(a.coordinatePolicy==="local_required_except_nonpositional_cancel"&&a.cancelLocalCoordinatesMatched===false):(a.coordinatePolicy===undefined&&a.cancelLocalCoordinatesMatched===undefined),"aggregate coordinate policy");
    for(const [j,e] of app.events.entries()){
      require(keys.every((k,kidx)=>e[k]===tuples[j][kidx])&&e.sourceVerified===true&&e.streamTimeVerified===true,"event identity and state");
      if(pass){
        require(e.coordinatePolicy===(j===9?"cancel_nonpositional":"local_required")&&e.coordinatesFinite===true&&e.coordinatesVerified===(j!==9),"actual coordinate evidence");
      }else require(e.coordinatesVerified===true&&e.coordinatePolicy===undefined&&e.coordinatesFinite===undefined,"prior coordinate evidence");
    }
    require(Array.isArray(app.displayObservations)&&app.displayObservations.length===(pass?8:5),"display count");
    for(const [j,d] of app.displayObservations.entries()){
      require(d.step===checkpoints[j][0]&&d.expectedMask===checkpoints[j][1]&&d.step<=app.events.length&&d.samples===samples[i][j],"checkpoint identity");
      require(d.matchPoints===36&&d.priorMarkerPoints===0&&d.verified===true,"checkpoint display");
    }
    return r;
  });
  return {archivedRecordsChecked:2,partialRun:expected[0][0],partialAcceptedEvents:9,partialRejectedEvents:1,partialActiveMask:3,partialDisplayCheckpoints:5,partialCancelVerified:false,priorExactCoordinateTransformKnown:false,completedRun:expected[1][0],acceptedEvents:12,rejectedEvents:0,normalMultiTouchVerified:true,pointerIndexShiftVerified:true,positionalEventsMatched:11,cancelCoordinatesFinite:true,cancelLocalCoordinatesMatched:false,cancelClearedVerified:true,freshGestureVerified:true,finalActiveMask:0,displayCheckpointsVerified:8,matchedSamplePoints:288,priorMarkerPoints:0,systemInitiatedCancellationVerified:false,physicalTouchVerified:false,inputLatencyMeasured:false,nativeArm64RuntimeVerified:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkTouchArchiveNegatives(records) {
  const cases=[
    ["record count",r=>r.pop()],
    ["record uniqueness",r=>r[1].run=r[0].run],
    ["archive identity",r=>r[1].job=0],
    ["archive identity",r=>r[1].aggregate.schema=1],
    ["scope",r=>r[1].aggregate.gameInputInjected=true],
    ["scope",r=>r[1].aggregate.nativeArm64Verified=true],
    ["scope",r=>r[1].aggregate.physicalTouchVerified=true],
    ["scope",r=>r[1].aggregate.sharedGameplayVerified=true],
    ["scope",r=>r[1].aggregate.screenshotsRetained=true],
    ["result summary",r=>r[0].aggregate.cancelClearedVerified=true],
    ["result summary",r=>r[1].aggregate.freshGestureVerified=false],
    ["result summary",r=>r[1].aggregate.displayCheckpointsVerified=7],
    ["run boundary",r=>r[0].aggregate.failureStage="sdk"],
    ["runtime identity",r=>r[1].aggregate.runtimeDiagnostic.runtimeBannerVersion="wrong"],
    ["touch self-test",r=>r[1].oracleSelfTest.negativeControlsRejected=42],
    ["coordinate self-test policy",r=>r[1].oracleSelfTest.positionalCoordinateMismatchRejected=false],
    ["inventory self-test",r=>r[1].inventorySelfTest.noBundledRetry=false],
    ["SDK admission policy",r=>r[1].aggregate.publicSdkInventory.previousBundledInstallRepeated=true],
    ["existing SDK packages",r=>r[1].aggregate.publicSdkInventory.packages["platforms;android-35"].install={attempted:true}],
    ["system image admission",r=>r[1].aggregate.publicSdkInventory.finalInventory["system-images;android-35;google_apis;x86_64"].initialDataLayout="userdata_image"],
    ["owned view identity",r=>r[1].aggregate.application.stableOwnedView=false],
    ["dispatch boundary",r=>r[0].aggregate.application.activeMask=0],
    ["dispatch boundary",r=>r[0].aggregate.application.firstReject="none"],
    ["dispatch boundary",r=>r[1].aggregate.application.acceptedEvents=11],
    ["event count",r=>r[1].aggregate.application.events.pop()],
    ["aggregate coordinate policy",r=>r[1].aggregate.cancelLocalCoordinatesMatched=true],
    ["aggregate coordinate policy",r=>r[0].aggregate.cancelLocalCoordinatesMatched=false],
    ["event identity and state",r=>r[1].aggregate.application.events[3].changedId=9],
    ["event identity and state",r=>r[1].aggregate.application.events[4].indexOf9=1],
    ["event identity and state",r=>r[1].aggregate.application.events[9].afterMask=3],
    ["event identity and state",r=>r[1].aggregate.application.events[10].beforeMask=2],
    ["event identity and state",r=>r[1].aggregate.application.events[9].streamTimeVerified=false],
    ["actual coordinate evidence",r=>r[1].aggregate.application.events[9].coordinatesVerified=true],
    ["actual coordinate evidence",r=>r[1].aggregate.application.events[9].coordinatesFinite=false],
    ["actual coordinate evidence",r=>r[1].aggregate.application.events[2].coordinatePolicy="cancel_nonpositional"],
    ["actual coordinate evidence",r=>r[1].aggregate.application.events[10].coordinatesVerified=false],
    ["prior coordinate evidence",r=>r[0].aggregate.application.events[8].coordinatesVerified=false],
    ["display count",r=>r[1].aggregate.application.displayObservations.pop()],
    ["checkpoint identity",r=>r[1].aggregate.application.displayObservations[5].expectedMask=3],
    ["checkpoint identity",r=>r[1].aggregate.application.displayObservations[6].step=10],
    ["checkpoint display",r=>r[1].aggregate.application.displayObservations[5].priorMarkerPoints=1],
    ["checkpoint display",r=>r[1].aggregate.application.displayObservations[7].matchPoints=35]
  ];
  let rejected=0;
  for(const [reason,mutate] of cases){
    const copy=JSON.parse(JSON.stringify(records));mutate(copy);
    let error;try{verifyTouchArchives(copy)}catch(e){error=e}
    if(error?.message!=="TOUCH: "+reason)throw Error("TOUCH negative control did not reject at expected boundary: "+reason);
    rejected++;
  }
  return rejected;
}

const touchRecords=[47561733669,47562567573].map(id=>JSON.parse(readFileSync(new URL("./evidence/"+id+".json",import.meta.url),"utf8")));
const touchArchives=verifyTouchArchives(touchRecords);
const touchNegatives=checkTouchArchiveNegatives(touchRecords);
// Batch 17: pre-AVD admission failure is not an audio-runtime failure.
function verifyAudioAdmissionArchive(r){
  const require=(ok,why)=>{if(!ok)throw Error("AUDIO_ADMISSION: "+why)};
  const a=r?.aggregate,h=a?.hostAudio,t=r?.oracleSelfTest,i=r?.inventorySelfTest;
  require(r?.run===47564659556&&r.job===145813576752&&r.sourceRevision==="b7b00f115c287ec5919815a4d89d2e34f757bcfc"&&a?.run===String(r.run)&&a.sourceRevision===r.sourceRevision&&a.schema===1&&a.evidenceKind==="owned_single_x86_64_app_audiotrack_lifecycle","identity");
  require(["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified","physicalPhonePairVerified","nativeArm64Verified","vulkanPresentationVerified","physicalDisplayVerified","screenshotsRetained","physicalAudioVerified","waveformCaptureVerified","audioSamplesRetained","microphoneUsed","gameAudioPlayed"].every(k=>a[k]===false),"scope");
  require(["syntheticApkBuilt","syntheticApkInstalled","pcmWriteVerified","initialPlaybackProgressVerified","pauseStableVerified","resumedPlaybackProgressVerified","stopResetVerified","trackReleaseVerified","hostOutputConnectionVerified","audioTrackLifecycleVerified","appResultObserved","probeCompleted"].every(k=>a[k]===false),"preboot result");
  require(a.failureStage==="host_audio_admission"&&a.outcome==="audio_backend_tokens_unverified"&&["application","guestIdentity","instrumentationResultCode","publicSdkInventory"].every(k=>!(k in a)),"failure boundary");
  require(a.emulatorVersion==="37.3.10"&&a.emulatorProvisionExitCode===0&&a.accelerationUsable===true&&a.runtimeDiagnostic?.sdkLauncherSelected===true&&a.runtimeDiagnostic?.launcherElfMachine===62&&a.runtimeDiagnostic?.sdkPackageVersion==="37.3.10"&&a.runtimeDiagnostic?.runtimeBannerVersion==="37.3.10"&&a.runtimeDiagnostic?.versionExitCode===0&&a.libpulseRepair?.attempted===true&&a.libpulseRepair?.installAttempted===true&&a.libpulseRepair?.verified===true&&a.runtimeDiagnostic?.libpulseCheck?.before?.status==="missing"&&a.runtimeDiagnostic?.libpulseCheck?.after?.status==="resolved","runtime identity");
  require(h&&["privateServerReady","singleNullSinkVerified","emptyPlaybackBeforeBoot","uncorkedOwnedSinkInputObserved","serverStopped","backendHelpOutputAdmitted","backendHelpInputDisabledAdmitted"].every(k=>h[k]===false)&&h.observations===0&&h.maxOwnedSinkInputs===0&&h.sourceOutputsAbsentAtObservations===true&&h.ownedStreamsOnlyAtObservations===true,"host admission defaults");
  require(Object.keys(h).sort().join(",")===[
    "privateServerReady","singleNullSinkVerified","emptyPlaybackBeforeBoot","sourceOutputsAbsentAtObservations",
    "ownedStreamsOnlyAtObservations","observations","maxOwnedSinkInputs","uncorkedOwnedSinkInputObserved",
    "serverStopped","backendHelpOutputAdmitted","backendHelpInputDisabledAdmitted"].sort().join(","),"no retrospective host evidence");
  require(t?.oracleSelfTestPassed===true&&t.negativeControlsRejected===42&&t.writeWithoutProgressNotPromoted===true&&t.guestWithoutHostConnectionNotPromoted===true&&t.pauseWithoutResumeNotPromoted===true,"audio self-test");
  require(i?.inventoryOraclePassed===true&&i.noBundledRetry===true&&i.incompletePackageRejected===true&&i.missingPackageFailureStops===true&&i.rawSdkOutputRetained===false&&i.initialDataLayoutOraclePassed===true&&i.missingOrAmbiguousDataRejected===true,"SDK self-test");
  return {archivedRecordsChecked:1,run:r.run,failedStage:a.failureStage,priorOutputHelpAdmitted:false,priorInputHelpAdmitted:false,priorHelpExitCodesKnown:false,priorBackendUnsupportedProven:false,privateServerStarted:false,hostStreamsObserved:0,absenceOfRecordingMeasured:false,guestBooted:false,audioTrackTested:false,physicalAudioVerified:false,nativeArm64RuntimeVerified:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkAudioAdmissionArchiveNegatives(r){
  const cases=[
    ["identity",x=>x.job=0],["scope",x=>x.aggregate.microphoneUsed=true],
    ["scope",x=>x.aggregate.waveformCaptureVerified=true],["scope",x=>x.aggregate.nativeArm64Verified=true],
    ["preboot result",x=>x.aggregate.syntheticApkBuilt=true],["preboot result",x=>x.aggregate.audioTrackLifecycleVerified=true],
    ["failure boundary",x=>x.aggregate.failureStage="pcm_write"],["failure boundary",x=>x.aggregate.guestIdentity={abi:"x86_64"}],
    ["failure boundary",x=>x.aggregate.publicSdkInventory={}],["runtime identity",x=>x.aggregate.runtimeDiagnostic.runtimeBannerVersion="wrong"],
    ["host admission defaults",x=>x.aggregate.hostAudio.observations=1],
    ["host admission defaults",x=>x.aggregate.hostAudio.privateServerReady=true],
    ["host admission defaults",x=>x.aggregate.hostAudio.backendHelpOutputAdmitted=true],
    ["no retrospective host evidence",x=>x.aggregate.hostAudio.outputHelpExitCode=1],
    ["no retrospective host evidence",x=>x.aggregate.hostAudio.toolsPresentBefore=true],
    ["audio self-test",x=>x.oracleSelfTest.guestWithoutHostConnectionNotPromoted=false],
    ["SDK self-test",x=>x.inventorySelfTest.initialDataLayoutOraclePassed=false]
  ];
  let count=0;
  for(const [why,mutate] of cases){
    const copy=JSON.parse(JSON.stringify(r));mutate(copy);
    let err;try{verifyAudioAdmissionArchive(copy)}catch(e){err=e}
    if(err?.message!=="AUDIO_ADMISSION: "+why)throw Error("AUDIO_ADMISSION mutation did not reject: "+why);
    count++;
  }
  return count;
}

const audioAdmissionRecord=JSON.parse(readFileSync(new URL("./evidence/47564659556.json",import.meta.url),"utf8"));
const audioAdmissionArchive=verifyAudioAdmissionArchive(audioAdmissionRecord);
const audioAdmissionNegatives=checkAudioAdmissionArchiveNegatives(audioAdmissionRecord);
// Batch 17b: observed help metadata must never be promoted to audio runtime admission.
function verifyAudioHelpArchive(r){
  const require=(ok,why)=>{if(!ok)throw Error("AUDIO_HELP: "+why)};
  const a=r?.aggregate,t=r?.classifierSelfTest;
  require(r?.run===47566538543&&r.job===145819463471&&r.sourceRevision==="13aec0bff5a5f100778b9a96a3077ccf9a761943"&&a?.run===String(r.run)&&a.sourceRevision===r.sourceRevision&&a.schema===1&&a.evidenceKind==="emulator_audio_help_metadata_only"&&a.priorBlockedRun===47564659556&&a.priorHelpExitCodesKnown===false,"archive identity");
  require(["avdCreated","guestBootAttempted","androidImageInstalled","audioServerStarted","audioBackendSelected","audioTrackTested","gameApkBuilt","gameApkInstalled","gameAudioPlayed","privateAssetsUsed","microphoneUsed","audioSamplesRetained","rawHelpRetained","nativeArm64Verified","physicalAudioVerified","sharedGameplayVerified","externalProbeTargets"].every(k=>a[k]===false),"metadata-only scope");
  require(a.diagnosticCompleted===true&&a.isolatedAvdHomeRemainedEmpty===true&&a.outcome==="help_metadata_observed_not_audio_admission"&&a.failureStage===undefined&&["application","guestIdentity","instrumentationResultCode","publicSdkInventory","hostAudio"].every(k=>!(k in a)),"diagnostic boundary");
  require(a.emulatorVersion==="37.3.10"&&a.sameReportedVersionAsBlockedRun===true&&a.emulatorProvisionExitCode===0&&a.runtimeDiagnostic?.sdkLauncherSelected===true&&a.runtimeDiagnostic?.launcherElfMachine===62&&a.runtimeDiagnostic?.sdkPackageVersion===a.emulatorVersion&&a.runtimeDiagnostic?.runtimeBannerVersion===a.emulatorVersion&&a.runtimeDiagnostic?.versionExitCode===0&&a.libpulseRepair?.attempted===true&&a.libpulseRepair?.installAttempted===true&&a.libpulseRepair?.verified===true&&a.runtimeDiagnostic?.libpulseCheck?.before?.status==="missing"&&a.runtimeDiagnostic?.libpulseCheck?.after?.status==="resolved"&&a.launcherSha256==="5c48296df39c35bad694a361312e3c9915e47d4061eed475b061c98625599173","launcher identity");
  require(t?.helpClassifierSelfTestPassed===true&&t.fixturesChecked===15&&t.helpNotPromotedToRuntimeSupport===true&&t.legacyRegexComparedSeparately===true&&t.descriptionCannotCrossLineOrStream===true,"classifier self-test");
  const names=["general","all","audio","output","input","hardware","qemu"];
  const options=["audio","audio-in","audio-out","no-audio","noaudio","audiodev","audio-help"];
  const mentions=["QEMU_AUDIO_DRV","QEMU_AUDIO_OUT_DRV","QEMU_AUDIO_IN_DRV","hw.audioInput","hw.audioOutput"];
  const trueOptions=[["audio","no-audio","noaudio"],["audio","no-audio","noaudio"],[],[],[],[],["no-audio","audio-help"]];
  const sameKeys=(v,keys)=>v&&typeof v==="object"&&!Array.isArray(v)&&Object.keys(v).sort().join(",")===[...keys].sort().join(",");
  require(sameKeys(a.probes,names),"probe inventory");
  for(const [i,name] of names.entries()){
    const x=a.probes[name],ok=[0,1,2,6].includes(i);
    require(sameKeys(x,["exitCode","category","stdoutNonempty","stderrNonempty","optionRows","knownBackendRows","pulseRowWithDescription","environmentOrHardwareMentions","priorOutputRegexMatched","priorInputRegexMatched"])&&x.exitCode===(ok?0:1)&&x.category===(ok?"help_returned":"unknown_option_or_topic")&&x.stdoutNonempty===ok&&x.stderrNonempty===!ok,"help command result");
    require(sameKeys(x.optionRows,options)&&options.every(k=>x.optionRows[k]===trueOptions[i].includes(k)),"option row observations");
    require(Array.isArray(x.knownBackendRows)&&JSON.stringify(x.knownBackendRows)===JSON.stringify(i===1?["none","alsa","oss","sdl"]:[])&&x.pulseRowWithDescription===false,"backend row observations");
    require(sameKeys(x.environmentOrHardwareMentions,mentions)&&mentions.every((k,j)=>x.environmentOrHardwareMentions[k]===(i===1&&j<3)),"environment mentions");
    require(x.priorOutputRegexMatched===false&&x.priorInputRegexMatched===(i===1),"legacy regex observations");
  }
  const summaryKeys=["priorOutputGateWouldPass","priorInputGateWouldPass","legacyOutputTopicReturned","legacyInputTopicReturned","anyAudioOutOptionRow","anyAudioInOptionRow","qemuAudiodevOptionRow","audioInputHardwareMention","audioOutputHardwareMention","runtimeBackendSupportVerified","safeInputDisabledVerified","audioOutputConnectionVerified","audioTrackTested"];
  require(sameKeys(a.summary,summaryKeys)&&summaryKeys.every(k=>a.summary[k]===false),"summary and nonpromotion");
  return {archivedRecordsChecked:1,run:r.run,priorBlockedRun:a.priorBlockedRun,helpCommandsObserved:7,successfulHelpCommands:4,unknownOptionOrTopicCommands:3,legacyOutputTopicExitCode:1,legacyInputTopicExitCode:1,knownHelpBackendRows:["none","alsa","oss","sdl"],pulseBackendRowObserved:false,separateAudioInOutOptionRowsObserved:false,priorExactHelpExitCodesKnown:false,runtimeBackendSupportVerified:false,safeInputDisabledVerified:false,guestBooted:false,audioTrackTested:false,physicalAudioVerified:false,nativeArm64RuntimeVerified:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkAudioHelpArchiveNegatives(r){
  const cases=[
    ["archive identity",x=>x.job=0],
    ["archive identity",x=>x.aggregate.priorHelpExitCodesKnown=true],
    ["metadata-only scope",x=>x.aggregate.avdCreated=true],
    ["metadata-only scope",x=>x.aggregate.guestBootAttempted=true],
    ["metadata-only scope",x=>x.aggregate.audioServerStarted=true],
    ["metadata-only scope",x=>x.aggregate.microphoneUsed=true],
    ["metadata-only scope",x=>x.aggregate.rawHelpRetained=true],
    ["metadata-only scope",x=>x.aggregate.nativeArm64Verified=true],
    ["diagnostic boundary",x=>x.aggregate.isolatedAvdHomeRemainedEmpty=false],
    ["diagnostic boundary",x=>x.aggregate.application={}],
    ["diagnostic boundary",x=>x.aggregate.outcome="audio_supported"],
    ["launcher identity",x=>x.aggregate.launcherSha256="0".repeat(64)],
    ["launcher identity",x=>x.aggregate.runtimeDiagnostic.runtimeBannerVersion="wrong"],
    ["classifier self-test",x=>x.classifierSelfTest.fixturesChecked=12],
    ["classifier self-test",x=>x.classifierSelfTest.descriptionCannotCrossLineOrStream=false],
    ["probe inventory",x=>delete x.aggregate.probes.qemu],
    ["help command result",x=>x.aggregate.probes.output.exitCode=0],
    ["help command result",x=>x.aggregate.probes.input.category="help_returned"],
    ["help command result",x=>x.aggregate.probes.hardware.stderrNonempty=false],
    ["option row observations",x=>x.aggregate.probes.all.optionRows["audio-out"]=true],
    ["option row observations",x=>x.aggregate.probes.qemu.optionRows.audiodev=true],
    ["backend row observations",x=>x.aggregate.probes.all.knownBackendRows.push("pa")],
    ["backend row observations",x=>x.aggregate.probes.all.pulseRowWithDescription=true],
    ["environment mentions",x=>x.aggregate.probes.all.environmentOrHardwareMentions["hw.audioInput"]=true],
    ["legacy regex observations",x=>x.aggregate.probes.input.priorInputRegexMatched=true],
    ["summary and nonpromotion",x=>x.aggregate.summary.runtimeBackendSupportVerified=true],
    ["summary and nonpromotion",x=>x.aggregate.summary.safeInputDisabledVerified=true],
    ["summary and nonpromotion",x=>x.aggregate.summary.audioOutputConnectionVerified=true],
    ["summary and nonpromotion",x=>x.aggregate.summary.audioTrackTested=true]
  ];
  let rejected=0;
  for(const [why,mutate] of cases){
    const copy=JSON.parse(JSON.stringify(r));mutate(copy);let err;
    try{verifyAudioHelpArchive(copy)}catch(e){err=e}
    if(err?.message!=="AUDIO_HELP: "+why)throw Error("AUDIO_HELP mutation did not reject: "+why);
    rejected++;
  }
  return rejected;
}

const audioHelpRecord=JSON.parse(readFileSync(new URL("./evidence/47566538543.json",import.meta.url),"utf8"));
const audioHelpArchive=verifyAudioHelpArchive(audioHelpRecord);
const audioHelpNegatives=checkAudioHelpArchiveNegatives(audioHelpRecord);
// Batch 18: preserve write, settled readback, and observed process lifetime boundaries independently.
function verifyCheckpointArchive(r) {
  const require=(ok,why)=>{if(!ok)throw Error("CHECKPOINT: "+why)};
  const a=r?.aggregate,t=r?.oracleSelfTest,s=r?.inventorySelfTest;
  require(r?.run===47569581094&&r.job===145829085226&&r.sourceRevision==="250b5ee28126aa46766f2dad7a71a015b69709b6"&&a?.run===String(r.run)&&a.sourceRevision===r.sourceRevision&&a.schema===1&&a.evidenceKind==="owned_single_x86_64_app_atomic_checkpoint","archive identity");
  require(["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified","physicalPhonePairVerified","nativeArm64Verified","vulkanPresentationVerified","physicalDisplayVerified","screenshotsRetained","appDataCleared","externalStorageUsed","rawCheckpointRetained","gameSaveTouched","crashRecoveryVerified","powerLossDurabilityVerified"].every(k=>a[k]===false),"scope");
  require(["syntheticApkBuilt","syntheticApkInstalled","seedCommitVerified","explicitRollbackVerified","rollbackPersistedAcrossProcessVerified","replacementCommitVerified","replacementPersistedAcrossProcessVerified","distinctProcessLifetimesVerified","checkpointLifecycleVerified","appResultObserved","probeCompleted"].every(k=>a[k]===true)&&a.completedPhases===4&&a.failureStage===undefined&&a.outcome==="private_atomic_checkpoint_and_explicit_rollback_across_four_processes_verified","result summary");
  require(a.emulatorVersion==="37.3.10"&&a.accelerationUsable===true&&a.emulatorProvisionExitCode===0&&a.runtimeDiagnostic?.sdkLauncherSelected===true&&a.runtimeDiagnostic?.launcherElfMachine===62&&a.runtimeDiagnostic?.sdkPackageVersion===a.emulatorVersion&&a.runtimeDiagnostic?.runtimeBannerVersion===a.emulatorVersion&&a.runtimeDiagnostic?.versionExitCode===0&&a.libpulseRepair?.attempted===true&&a.libpulseRepair?.installAttempted===true&&a.libpulseRepair?.verified===true&&a.runtimeDiagnostic?.libpulseCheck?.before?.status==="missing"&&a.runtimeDiagnostic?.libpulseCheck?.after?.status==="resolved","runtime identity");
  require(t?.oracleSelfTestPassed===true&&t.negativeControlsRejected===46&&t.finishWithoutReadbackNotPromoted===true&&t.rollbackWithoutFreshProcessNotPromoted===true&&t.samePidOrUidChangeRejected===true&&t.partialCheckpointNotPromoted===true,"checkpoint self-test");
  require(s?.inventoryOraclePassed===true&&s.noBundledRetry===true&&s.incompletePackageRejected===true&&s.missingPackageFailureStops===true&&s.rawSdkOutputRetained===false&&s.initialDataLayoutOraclePassed===true&&s.missingOrAmbiguousDataRejected===true,"inventory self-test");
  const platform="platforms;android-35",tools="build-tools;35.0.0",image="system-images;android-35;google_apis;x86_64";
  const inv=a.publicSdkInventory,p=inv?.packages,fin=inv?.finalInventory;
  const empty=x=>Array.isArray(x)&&x.length===0;
  const keys=(v,ks)=>v&&typeof v==="object"&&!Array.isArray(v)&&Object.keys(v).sort().join(",")===[...ks].sort().join(",");
  const present=(v,rev,jar,layout)=>v?.state==="present"&&v.metadataMatches===true&&v.revision?.join(",")===rev&&empty(v.missingRequiredFiles)&&empty(v.nonExecutableTools)&&v.platformJarReadable===jar&&v.initialDataLayout===layout;
  require(inv?.policy==="inventory_first_verified_initial_data_layout_no_retry"&&inv.previousBundledInstallRepeated===false&&inv.availableGiBAtStart===87&&inv.outcome==="existing_and_individually_verified_packages"&&a.publicSdkInstallExitCode===undefined&&keys(p,[platform,tools,image])&&keys(fin,[platform,tools,image]),"SDK admission policy");
  require(p[platform].install===null&&p[platform].after===null&&present(p[platform].before,"2,0,0",true,null)&&present(fin[platform],"2,0,0",true,null)&&p[tools].install===null&&p[tools].after===null&&present(p[tools].before,"35,0,0",null,null)&&present(fin[tools],"35,0,0",null,null),"existing SDK packages");
  const x=p[image];
  require(x.before?.state==="absent"&&x.before.metadataMatches===false&&x.before.revision===null&&x.before.initialDataLayout===null&&x.install?.attempted===true&&x.install.exitCode===0&&empty(x.install.categories)&&present(x.after,"9,0,0",null,"official_empty_data_marker")&&present(fin[image],"9,0,0",null,"official_empty_data_marker"),"system image admission");
  require(a.guestIdentity?.abi==="x86_64"&&a.guestIdentity.kernel==="x86_64"&&a.guestIdentity.api===35&&a.guestIdentity.bootRuntimeMatches===true,"guest identity");
  const phases=["seed","rollback","replace","verify"],pids=[1980,2152,2394,2673],afterSamples=[3,3,4,3],uid=10209;
  // These are exact SHA-256 values independently regenerated from the public BLCP format before publication.
  const hashes=[null,"1c93feff7606f1b26c1340bef651a54a05f16da32134dada9af9dd01c44aa3fd","bc044576e459d841b4273e92d5f4fd46f1816231050637f614ba91caaa0d85d1"];
  const absence=(v,samples)=>keys(v,["samples","consecutiveAbsentSamples","ownedProcessAbsent","priorPidsAbsent"])&&v.samples===samples&&v.consecutiveAbsentSamples===2&&v.ownedProcessAbsent===true&&v.priorPidsAbsent===true;
  const readFlags=["directoryCleanBefore","directoryCleanAfter","headerVerified","baseReadMatches","expectedBytesMatch"];
  let reads=0,bytes=0;
  const inspect=(v,g)=>{
    if(g===null){require(v===null,"absent read boundary");return;}
    require(keys(v,[...readFlags,"bytes","baseBytes","generation","sha256","baseSha256"])&&v.generation===g&&v.bytes===512&&v.baseBytes===512&&v.sha256===hashes[g]&&v.baseSha256===hashes[g],"read generation size digest");
    require(readFlags.every(k=>v[k]===true),"settled read evidence");
    reads++;bytes+=v.bytes;
  };
  require(Array.isArray(a.phases)&&a.phases.length===4,"phase inventory");
  for(const [i,row] of a.phases.entries()){
    require(keys(row,["phase","before","application","instrumentationCode","after"])&&row.phase===phases[i]&&row.instrumentationCode===-1,"phase order and result");
    require(absence(row.before,2)&&absence(row.after,afterSamples[i]),"observed process absence");
    const app=row.application,commit=i===0||i===2,rollback=i===1,writing=i!==3,count=commit?512:rollback?73:-1;
    require(app?.phase===phases[i]&&app.boundary==="complete"&&app.outcome==="pass"&&app.uid===uid&&app.pid===pids[i]&&app.primaryAbi==="x86_64"&&app.kernelArch==="x86_64"&&["appUidVerified","processNameVerified","process64Bit","privateDirectoryVerified"].every(k=>app[k]===true),"app process identity");
    require(app.initialEmptyVerified===(i===0)&&app.cleanupFailWriteAttempted===false,"initial directory and cleanup");
    require(app.startWriteReturned===writing&&app.finishWriteReturned===commit&&app.failWriteReturned===rollback&&app.writeMode===(commit?"commit":rollback?"rollback":"none")&&app.writeReturnedBytes===count&&app.stagedSize===count&&app.stagedPosition===count,"write boundary");
    inspect(app.beforeRead,i===0?null:i===3?2:1);
    inspect(app.afterRead,i===3?null:i===2?2:1);
  }
  require(new Set(a.phases.map(x=>x.application.pid)).size===4&&reads===6&&bytes===3072&&hashes[1]!==hashes[2],"aggregate read/process counts");
  return {archivedRecordsChecked:1,run:r.run,completedPhases:4,distinctSyntheticProcesses:4,stableSyntheticUid:true,observedBeforeAfterAbsenceBoundaries:8,consecutiveAbsenceSamplesRequired:2,commitsVerified:2,explicitRollbackVerified:true,partialReplacementBytes:73,committedRecordBytes:512,verifiedReadObservations:reads,verifiedReadBytes:bytes,readObservationsAcrossNewProcesses:3,rollbackPersistedAcrossProcessVerified:true,replacementPersistedAcrossProcessVerified:true,finalGeneration:2,crashRecoveryVerified:false,powerLossDurabilityVerified:false,concurrentWritersVerified:false,nativeArm64RuntimeVerified:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkCheckpointArchiveNegatives(r){
  const cases=[
    ["archive identity",x=>x.job=0],
    ["archive identity",x=>x.aggregate.sourceRevision="wrong"],
    ["scope",x=>x.aggregate.gameSaveTouched=true],
    ["scope",x=>x.aggregate.appDataCleared=true],
    ["scope",x=>x.aggregate.crashRecoveryVerified=true],
    ["scope",x=>x.aggregate.powerLossDurabilityVerified=true],
    ["scope",x=>x.aggregate.nativeArm64Verified=true],
    ["scope",x=>x.aggregate.sharedGameplayVerified=true],
    ["result summary",x=>x.aggregate.completedPhases=3],
    ["result summary",x=>x.aggregate.rollbackPersistedAcrossProcessVerified=false],
    ["result summary",x=>x.aggregate.replacementPersistedAcrossProcessVerified=false],
    ["runtime identity",x=>x.aggregate.runtimeDiagnostic.launcherElfMachine=183],
    ["checkpoint self-test",x=>x.oracleSelfTest.negativeControlsRejected=45],
    ["checkpoint self-test",x=>x.oracleSelfTest.rollbackWithoutFreshProcessNotPromoted=false],
    ["inventory self-test",x=>x.inventorySelfTest.missingOrAmbiguousDataRejected=false],
    ["SDK admission policy",x=>x.aggregate.publicSdkInventory.previousBundledInstallRepeated=true],
    ["existing SDK packages",x=>x.aggregate.publicSdkInventory.packages["platforms;android-35"].install={attempted:true}],
    ["system image admission",x=>x.aggregate.publicSdkInventory.finalInventory["system-images;android-35;google_apis;x86_64"].initialDataLayout="raw"],
    ["guest identity",x=>x.aggregate.guestIdentity.kernel="aarch64"],
    ["phase inventory",x=>x.aggregate.phases.pop()],
    ["phase order and result",x=>x.aggregate.phases[1].phase="replace"],
    ["phase order and result",x=>x.aggregate.phases[2].instrumentationCode=0],
    ["observed process absence",x=>x.aggregate.phases[1].before.priorPidsAbsent=false],
    ["observed process absence",x=>x.aggregate.phases[2].after.ownedProcessAbsent=false],
    ["observed process absence",x=>x.aggregate.phases[3].after.consecutiveAbsentSamples=1],
    ["observed process absence",x=>x.aggregate.phases[0].before.samples=1],
    ["app process identity",x=>x.aggregate.phases[1].application.pid=1980],
    ["app process identity",x=>x.aggregate.phases[2].application.uid=10210],
    ["app process identity",x=>x.aggregate.phases[3].application.processNameVerified=false],
    ["app process identity",x=>x.aggregate.phases[0].application.privateDirectoryVerified=false],
    ["initial directory and cleanup",x=>x.aggregate.phases[0].application.initialEmptyVerified=false],
    ["initial directory and cleanup",x=>x.aggregate.phases[1].application.cleanupFailWriteAttempted=true],
    ["write boundary",x=>x.aggregate.phases[0].application.finishWriteReturned=false],
    ["write boundary",x=>x.aggregate.phases[1].application.failWriteReturned=false],
    ["write boundary",x=>x.aggregate.phases[1].application.stagedSize=512],
    ["write boundary",x=>x.aggregate.phases[1].application.stagedPosition=72],
    ["write boundary",x=>x.aggregate.phases[3].application.startWriteReturned=true],
    ["absent read boundary",x=>x.aggregate.phases[3].application.afterRead=x.aggregate.phases[3].application.beforeRead],
    ["read generation size digest",x=>x.aggregate.phases[1].application.afterRead.generation=2],
    ["read generation size digest",x=>x.aggregate.phases[2].application.beforeRead=x.aggregate.phases[2].application.afterRead],
    ["read generation size digest",x=>x.aggregate.phases[3].application.beforeRead.sha256="0".repeat(64)],
    ["read generation size digest",x=>x.aggregate.phases[2].application.afterRead.baseBytes=511],
    ["settled read evidence",x=>x.aggregate.phases[1].application.afterRead.directoryCleanBefore=false],
    ["settled read evidence",x=>x.aggregate.phases[2].application.afterRead.directoryCleanAfter=false],
    ["settled read evidence",x=>x.aggregate.phases[3].application.beforeRead.baseReadMatches=false],
    ["settled read evidence",x=>x.aggregate.phases[3].application.beforeRead.expectedBytesMatch=false]
  ];
  let rejected=0;
  for(const [why,mutate] of cases){
    const copy=JSON.parse(JSON.stringify(r));mutate(copy);
    let err;try{verifyCheckpointArchive(copy)}catch(e){err=e}
    if(err?.message!=="CHECKPOINT: "+why)throw Error("CHECKPOINT mutation did not reject: "+why);
    rejected++;
  }
  return rejected;
}

const checkpointRecord=JSON.parse(readFileSync(new URL("./evidence/47569581094.json",import.meta.url),"utf8"));
const checkpointArchive=verifyCheckpointArchive(checkpointRecord);
const checkpointNegatives=checkCheckpointArchiveNegatives(checkpointRecord);
// Batch 19: distinguish actual stopped suspension, original-instance return, and final callback retirement.
function verifyCoverArchive(r){
  const require=(ok,why)=>{if(!ok)throw Error("COVER: "+why)};
  const a=r?.aggregate,t=r?.oracleSelfTest,s=r?.inventorySelfTest;
  require(r?.run===47571444060&&r.job===145834997291&&r.sourceRevision==="a7e6738e8c9dd9ca390de969faffd20b5de109c3"&&a?.run===String(r.run)&&a.sourceRevision===r.sourceRevision&&a.schema===1&&a.evidenceKind==="owned_single_x86_64_app_cover_return_work","archive identity");
  require(["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified","physicalPhonePairVerified","nativeArm64Verified","vulkanPresentationVerified","physicalDisplayVerified","screenshotsRetained","appWideBackgroundRestrictionVerified","externalHomeNavigationAttempted","gameWorkSuspended","activityRecreationAttempted","performanceMeasured"].every(k=>a[k]===false),"scope");
  require(["syntheticApkBuilt","syntheticApkInstalled","initialPeriodicWorkVerified","opaqueOwnedCoverVerified","stoppedWorkSuspensionVerified","sameInstanceReturnVerified","callbackRetirementVerified","coverReturnLifecycleVerified","appResultObserved","probeCompleted"].every(k=>a[k]===true)&&a.instrumentationResultCode===-1&&a.failureStage===undefined&&a.outcome==="owned_activity_cover_suspend_same_instance_return_and_callback_retirement_verified","result summary");
  require(a.emulatorVersion==="37.3.10"&&a.accelerationUsable===true&&a.emulatorProvisionExitCode===0&&a.runtimeDiagnostic?.sdkLauncherSelected===true&&a.runtimeDiagnostic?.launcherElfMachine===62&&a.runtimeDiagnostic?.sdkPackageVersion===a.emulatorVersion&&a.runtimeDiagnostic?.runtimeBannerVersion===a.emulatorVersion&&a.runtimeDiagnostic?.versionExitCode===0&&a.libpulseRepair?.attempted===true&&a.libpulseRepair?.installAttempted===true&&a.libpulseRepair?.verified===true&&a.runtimeDiagnostic?.libpulseCheck?.before?.status==="missing"&&a.runtimeDiagnostic?.libpulseCheck?.after?.status==="resolved","runtime identity");
  require(t?.oracleSelfTestPassed===true&&t.negativeControlsRejected===56&&t.pauseWithoutStopNotPromoted===true&&t.quietWithoutReturnNotPromoted===true&&t.duplicateCallbackLedgerRejected===true&&t.returnWithoutDisplayNotPromoted===true,"cover self-test");
  require(s?.inventoryOraclePassed===true&&s.noBundledRetry===true&&s.incompletePackageRejected===true&&s.missingPackageFailureStops===true&&s.rawSdkOutputRetained===false&&s.initialDataLayoutOraclePassed===true&&s.missingOrAmbiguousDataRejected===true,"inventory self-test");
  const platform="platforms;android-35",tools="build-tools;35.0.0",image="system-images;android-35;google_apis;x86_64";
  const inv=a.publicSdkInventory,p=inv?.packages,fin=inv?.finalInventory;
  const keys=(v,ks)=>v&&typeof v==="object"&&!Array.isArray(v)&&Object.keys(v).sort().join(",")===[...ks].sort().join(",");
  const equal=(v,w)=>JSON.stringify(v)===JSON.stringify(w);
  const empty=x=>Array.isArray(x)&&x.length===0;
  const present=(v,rev,jar,layout)=>v?.state==="present"&&v.metadataMatches===true&&v.revision?.join(",")===rev&&empty(v.missingRequiredFiles)&&empty(v.nonExecutableTools)&&v.platformJarReadable===jar&&v.initialDataLayout===layout;
  require(inv?.policy==="inventory_first_verified_initial_data_layout_no_retry"&&inv.previousBundledInstallRepeated===false&&inv.availableGiBAtStart===87&&inv.outcome==="existing_and_individually_verified_packages"&&a.publicSdkInstallExitCode===undefined&&keys(p,[platform,tools,image])&&keys(fin,[platform,tools,image]),"SDK admission policy");
  require(p[platform].install===null&&p[platform].after===null&&present(p[platform].before,"2,0,0",true,null)&&present(fin[platform],"2,0,0",true,null)&&p[tools].install===null&&p[tools].after===null&&present(p[tools].before,"35,0,0",null,null)&&present(fin[tools],"35,0,0",null,null),"existing SDK packages");
  const x=p[image];
  require(x.before?.state==="absent"&&x.before.metadataMatches===false&&x.before.revision===null&&x.before.initialDataLayout===null&&x.install?.attempted===true&&x.install.exitCode===0&&empty(x.install.categories)&&present(x.after,"9,0,0",null,"official_empty_data_marker")&&present(fin[image],"9,0,0",null,"official_empty_data_marker"),"system image admission");
  require(a.guestIdentity?.abi==="x86_64"&&a.guestIdentity.kernel==="x86_64"&&a.guestIdentity.api===35&&a.guestIdentity.bootRuntimeMatches===true,"guest identity");
  const app=a.application,flags=["appUidVerified","processNameVerified","process64Bit","coverLaunchRequested","coverFinishRequested","cleanupVerified"];
  require(keys(app,[...flags,"boundary","outcome","initial","stopped","returned","cleanup","primaryAbi","kernelArch","quiet","displays"])&&flags.every(k=>app[k]===true)&&app.boundary==="complete"&&app.outcome==="pass"&&app.primaryAbi==="x86_64"&&app.kernelArch==="x86_64","application identity");
  const bool=["sameOriginal","sameView","sameCover","sameTask","workReady","coverReady","workStarted","workResumed","workDestroyed","coverDestroyed","armed","active","pending","queued","coverTraceOverflow"];
  const num=["workCreations","coverCreations","token","ticks","posts","removed","activations","deactivations","violations"];
  const names=["initial","stopped","returned","cleanup"];
  const initial=["create","start","resume"],stopped=[...initial,"pause","stop"],returned=[...stopped,"restart","start","resume"],coverDone=[...stopped,"destroy"];
  const ticks=[3,11,18,18],posts=[4,12,20,20],removed=[0,1,1,2],activation=[1,1,2,2],deactivation=[0,1,1,2];
  function inspect(v,i){
    require(keys(v,[...bool,...num,"workTrace","coverTrace","activationBases"])&&bool.every(k=>typeof v[k]==="boolean")&&num.every(k=>Number.isInteger(v[k])),"snapshot schema");
    require(v.sameOriginal&&v.sameView&&v.sameCover&&!v.workDestroyed&&!v.coverTraceOverflow&&v.workCreations===1&&v.coverCreations===(i===0?0:1)&&v.token===731&&v.sameTask===(i!==0),"retained owner identity");
    require(v.workReady===(i!==1)&&v.workStarted===(i!==1)&&v.workResumed===(i!==1)&&v.coverReady===(i===1)&&v.coverDestroyed===(i>=2),"lifecycle state");
    require(equal(v.workTrace,[initial,stopped,returned,returned][i])&&equal(v.coverTrace,[[],initial,coverDone,coverDone][i]),"lifecycle trace");
    require(v.armed===(i!==3)&&v.active===(i===0||i===2)&&v.pending===v.active&&v.queued===v.pending&&v.violations===0,"callback ownership");
    require(v.ticks===ticks[i]&&v.posts===posts[i]&&v.removed===removed[i]&&v.posts===v.ticks+v.removed+Number(v.pending),"callback accounting");
    require(v.activations===activation[i]&&v.deactivations===deactivation[i]&&equal(v.activationBases,i<2?[0]:[0,11])&&v.activations===v.activationBases.length,"activation accounting");
  }
  names.forEach((name,i)=>inspect(app[name],i));
  require(Array.isArray(app.quiet)&&app.quiet.length===3,"quiet inventory");
  for(const [i,q] of app.quiet.entries()){
    require(keys(q,["elapsedMs","state"])&&q.elapsedMs===[0,551,1101][i]&&(i===0||q.elapsedMs-app.quiet[i-1].elapsedMs>=500),"quiet elapsed");
    inspect(q.state,1);
    require(Object.keys(app.stopped).every(k=>equal(q.state[k],app.stopped[k])),"quiet ledger");
  }
  require(Array.isArray(app.displays)&&app.displays.length===3,"display inventory");
  for(const [i,d] of app.displays.entries())require(keys(d,["phase","samples","matchPoints","otherColorPoints","verified"])&&d.phase===i&&d.samples===[3,1,1][i]&&d.matchPoints===9&&d.otherColorPoints===0&&d.verified===true,"display evidence");
  require(app.returned.ticks-app.stopped.ticks===7&&app.cleanup.posts===app.cleanup.ticks+app.cleanup.removed&&app.cleanup.activations===app.cleanup.deactivations,"final accounting");
  return {archivedRecordsChecked:1,run:r.run,initialTicks:3,stoppedTicks:11,quietObservedMs:1101,ticksDuringQuiet:0,returnedTicks:18,newTicksAfterReturn:7,posts:20,removedCallbacks:2,activations:2,deactivations:2,remainingCallbacks:0,workActivityCreations:1,coverActivityCreations:1,sameActivityAndViewVerified:true,retainedToken:731,displayCheckpoints:3,matchingColorPoints:27,otherColorPoints:0,appWideBackgroundRestrictionVerified:false,gameWorkSuspended:false,performanceMeasured:false,nativeArm64RuntimeVerified:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkCoverArchiveNegatives(r){
  const cases=[
    ["archive identity",x=>x.job=0],
    ["archive identity",x=>x.aggregate.sourceRevision="wrong"],
    ["scope",x=>x.aggregate.gameWorkSuspended=true],
    ["scope",x=>x.aggregate.appWideBackgroundRestrictionVerified=true],
    ["scope",x=>x.aggregate.activityRecreationAttempted=true],
    ["scope",x=>x.aggregate.nativeArm64Verified=true],
    ["scope",x=>x.aggregate.sharedGameplayVerified=true],
    ["result summary",x=>x.aggregate.instrumentationResultCode=0],
    ["result summary",x=>x.aggregate.stoppedWorkSuspensionVerified=false],
    ["result summary",x=>x.aggregate.callbackRetirementVerified=false],
    ["runtime identity",x=>x.aggregate.runtimeDiagnostic.launcherElfMachine=183],
    ["cover self-test",x=>x.oracleSelfTest.negativeControlsRejected=55],
    ["cover self-test",x=>x.oracleSelfTest.returnWithoutDisplayNotPromoted=false],
    ["inventory self-test",x=>x.inventorySelfTest.missingOrAmbiguousDataRejected=false],
    ["SDK admission policy",x=>x.aggregate.publicSdkInventory.previousBundledInstallRepeated=true],
    ["existing SDK packages",x=>x.aggregate.publicSdkInventory.packages["platforms;android-35"].install={attempted:true}],
    ["system image admission",x=>x.aggregate.publicSdkInventory.finalInventory["system-images;android-35;google_apis;x86_64"].initialDataLayout="raw"],
    ["guest identity",x=>x.aggregate.guestIdentity.kernel="aarch64"],
    ["application identity",x=>x.aggregate.application.coverFinishRequested=false],
    ["application identity",x=>x.aggregate.application.processNameVerified=false],
    ["snapshot schema",x=>delete x.aggregate.application.initial.pending],
    ["snapshot schema",x=>x.aggregate.application.stopped.queued=0],
    ["retained owner identity",x=>x.aggregate.application.returned.sameOriginal=false],
    ["retained owner identity",x=>x.aggregate.application.returned.sameView=false],
    ["retained owner identity",x=>x.aggregate.application.returned.token=730],
    ["retained owner identity",x=>x.aggregate.application.returned.workCreations=2],
    ["retained owner identity",x=>x.aggregate.application.stopped.sameTask=false],
    ["lifecycle state",x=>x.aggregate.application.stopped.workStarted=true],
    ["lifecycle state",x=>x.aggregate.application.stopped.coverReady=false],
    ["lifecycle state",x=>x.aggregate.application.returned.coverDestroyed=false],
    ["lifecycle trace",x=>x.aggregate.application.stopped.workTrace.pop()],
    ["lifecycle trace",x=>x.aggregate.application.returned.workTrace.splice(5,1)],
    ["lifecycle trace",x=>x.aggregate.application.returned.coverTrace.pop()],
    ["callback ownership",x=>x.aggregate.application.stopped.active=true],
    ["callback ownership",x=>x.aggregate.application.stopped.queued=true],
    ["callback ownership",x=>x.aggregate.application.cleanup.pending=true],
    ["callback ownership",x=>x.aggregate.application.returned.violations=1],
    ["callback accounting",x=>x.aggregate.application.initial.posts=5],
    ["callback accounting",x=>x.aggregate.application.stopped.ticks=12],
    ["callback accounting",x=>{x.aggregate.application.returned.removed++;x.aggregate.application.returned.posts++}],
    ["callback accounting",x=>x.aggregate.application.cleanup.removed=1],
    ["activation accounting",x=>x.aggregate.application.returned.activationBases=[0,10]],
    ["activation accounting",x=>x.aggregate.application.returned.activations=3],
    ["activation accounting",x=>x.aggregate.application.cleanup.deactivations=1],
    ["quiet inventory",x=>x.aggregate.application.quiet.pop()],
    ["quiet elapsed",x=>x.aggregate.application.quiet[1].elapsedMs=499],
    ["quiet elapsed",x=>x.aggregate.application.quiet[2].elapsedMs=1100],
    ["callback accounting",x=>{x.aggregate.application.quiet[2].state.ticks++;x.aggregate.application.quiet[2].state.posts++}],
    ["callback ownership",x=>x.aggregate.application.quiet[1].state.pending=true],
    ["display inventory",x=>x.aggregate.application.displays.pop()],
    ["display evidence",x=>x.aggregate.application.displays[0].matchPoints=8],
    ["display evidence",x=>x.aggregate.application.displays[1].otherColorPoints=1],
    ["display evidence",x=>x.aggregate.application.displays[2].verified=false],
    ["display evidence",x=>x.aggregate.application.displays[2].phase=1],
    ["display evidence",x=>x.aggregate.application.displays[0].samples=0]
  ];
  let rejected=0;
  for(const [why,mutate] of cases){
    const copy=JSON.parse(JSON.stringify(r));mutate(copy);
    let err;try{verifyCoverArchive(copy)}catch(e){err=e}
    if(err?.message!=="COVER: "+why)throw Error("COVER mutation did not reject: "+why+" / "+err?.message);
    rejected++;
  }
  return rejected;
}

const coverRecord=JSON.parse(readFileSync(new URL("./evidence/47571444060.json",import.meta.url),"utf8"));
const coverArchive=verifyCoverArchive(coverRecord);
const coverNegatives=checkCoverArchiveNegatives(coverRecord);
// Batch 20: exact observed ingress, framework-generated cancellation, and subsequent ownership.
function verifyInterceptArchive(r){
  const require=(ok,why)=>{if(!ok)throw Error("INTERCEPT: "+why)};
  const a=r?.aggregate,t=r?.oracleSelfTest,s=r?.inventorySelfTest;
  require(r?.run===47573296387&&r.job===145840835915&&r.sourceRevision==="4b1f8b39cd137b5f230f5825c29c97b6737d3d42"&&a?.run===String(r.run)&&a.sourceRevision===r.sourceRevision&&a.schema===1&&a.evidenceKind==="owned_single_x86_64_app_parent_intercept_cancel","archive identity");
  require(["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified","physicalPhonePairVerified","nativeArm64Verified","vulkanPresentationVerified","physicalDisplayVerified","screenshotsRetained","explicitCancelInjected","windowManagerCancellationVerified","physicalTouchVerified","gameInputInjected","inputLatencyMeasured"].every(k=>a[k]===false),"scope");
  require(["syntheticApkBuilt","syntheticApkInstalled","childInitialDeliveryVerified","frameworkChildCancelVerified","parentStreamCompletionVerified","freshChildGestureVerified","parentInterceptLifecycleVerified","appResultObserved","probeCompleted"].every(k=>a[k]===true)&&a.displayCheckpointsVerified===6&&a.instrumentationResultCode===-1&&a.failureStage===undefined&&a.outcome==="owned_framework_generated_child_cancel_parent_completion_fresh_child_verified","result summary");
  require(a.emulatorVersion==="37.3.10"&&a.accelerationUsable===true&&a.emulatorProvisionExitCode===0&&a.runtimeDiagnostic?.sdkLauncherSelected===true&&a.runtimeDiagnostic?.launcherElfMachine===62&&a.runtimeDiagnostic?.sdkPackageVersion===a.emulatorVersion&&a.runtimeDiagnostic?.runtimeBannerVersion===a.emulatorVersion&&a.runtimeDiagnostic?.versionExitCode===0&&a.libpulseRepair?.attempted===true&&a.libpulseRepair?.installAttempted===true&&a.libpulseRepair?.verified===true&&a.runtimeDiagnostic?.libpulseCheck?.before?.status==="missing"&&a.runtimeDiagnostic?.libpulseCheck?.after?.status==="resolved","runtime identity");
  require(t?.oracleSelfTestPassed===true&&t.negativeControlsRejected===49&&t.injectedCancelRejected===true&&t.triggerMoveNotParentDelivery===true&&t.cancelCoordinateMismatchReportedNotRequired===true&&t.cancelWithoutParentCompletionOrFreshGestureNotPromoted===true,"intercept self-test");
  require(s?.inventoryOraclePassed===true&&s.noBundledRetry===true&&s.incompletePackageRejected===true&&s.missingPackageFailureStops===true&&s.rawSdkOutputRetained===false&&s.initialDataLayoutOraclePassed===true&&s.missingOrAmbiguousDataRejected===true,"inventory self-test");
  const platform="platforms;android-35",tools="build-tools;35.0.0",image="system-images;android-35;google_apis;x86_64",inv=a.publicSdkInventory,p=inv?.packages,fin=inv?.finalInventory;
  const keys=(v,ks)=>v&&typeof v==="object"&&!Array.isArray(v)&&Object.keys(v).sort().join(",")===[...ks].sort().join(",");
  const empty=x=>Array.isArray(x)&&x.length===0;
  const present=(v,rev,jar,layout)=>v?.state==="present"&&v.metadataMatches===true&&v.revision?.join(",")===rev&&empty(v.missingRequiredFiles)&&empty(v.nonExecutableTools)&&v.platformJarReadable===jar&&v.initialDataLayout===layout;
  require(inv?.policy==="inventory_first_verified_initial_data_layout_no_retry"&&inv.previousBundledInstallRepeated===false&&inv.availableGiBAtStart===83&&inv.outcome==="existing_and_individually_verified_packages"&&a.publicSdkInstallExitCode===undefined&&keys(p,[platform,tools,image])&&keys(fin,[platform,tools,image]),"SDK admission policy");
  require(p[platform].install===null&&p[platform].after===null&&present(p[platform].before,"2,0,0",true,null)&&present(fin[platform],"2,0,0",true,null)&&p[tools].install===null&&p[tools].after===null&&present(p[tools].before,"35,0,0",null,null)&&present(fin[tools],"35,0,0",null,null),"existing SDK packages");
  const x=p[image];
  require(x.before?.state==="absent"&&x.before.metadataMatches===false&&x.before.revision===null&&x.before.initialDataLayout===null&&x.install?.attempted===true&&x.install.exitCode===0&&empty(x.install.categories)&&present(x.after,"9,0,0",null,"official_empty_data_marker")&&present(fin[image],"9,0,0",null,"official_empty_data_marker"),"system image admission");
  require(a.guestIdentity?.abi==="x86_64"&&a.guestIdentity.kernel==="x86_64"&&a.guestIdentity.api===35&&a.guestIdentity.bootRuntimeMatches===true,"guest identity");
  const app=a.application,flags=["appUidVerified","processNameVerified","process64Bit","stableOwnedHierarchy"],counters=["childCancels","childUps","parentMoves","parentUps","intercepts"];
  require(keys(app,[...flags,...counters,"boundary","outcome","primaryAbi","kernelArch","viewWidth","viewHeight","injectionAttempts","injectionCallsReturned","injectedCancelCount","acceptedEvents","rejectedEvents","firstReject","activeMask","events","displayObservations"])&&flags.every(k=>app[k]===true)&&app.boundary==="complete"&&app.outcome==="pass"&&app.primaryAbi==="x86_64"&&app.kernelArch==="x86_64"&&app.viewWidth===828&&app.viewHeight===1668,"application identity");
  require(app.injectionAttempts===7&&app.injectionCallsReturned===7&&app.acceptedEvents===7&&app.rejectedEvents===0&&app.injectedCancelCount===0&&app.firstReject==="none"&&app.activeMask===0&&counters.every(k=>app[k]===1),"application accounting");
  const expected=[
    [0,3,0,1,[["inspect",0,false],["child",0,false]]],
    [2,3,1,1,[["inspect",2,false],["child",2,false]]],
    [2,3,1,2,[["inspect",2,true],["child",3,false]]],
    [2,3,2,2,[["parent",2,false]]],
    [1,3,2,0,[["parent",1,false]]],
    [0,9,0,1,[["inspect",0,false],["child",0,false]]],
    [1,9,1,0,[["inspect",1,false],["child",1,false]]]
  ];
  require(Array.isArray(app.events)&&app.events.length===7,"event inventory");
  let callbackCount=0,positionalMatches=0,cancelCount=0;
  for(const [i,e] of app.events.entries()){
    const [action,id,before,after,calls]=expected[i];
    require(keys(e,["step","injectedAction","id","beforeMask","afterMask","ingressVerified","handled","callbacks",...counters])&&e.step===i+1&&e.injectedAction===action&&e.id===id&&e.ingressVerified===true&&e.handled===true&&e.beforeMask===before&&e.afterMask===after,"ingress transition");
    const values=[i>=2,i>=6,i>=3,i>=4,i>=2].map(Number);
    require(counters.every((k,j)=>e[k]===values[j]),"per-event counters");
    require(Array.isArray(e.callbacks)&&e.callbacks.length===calls.length,"callback count");
    for(const [j,q] of e.callbacks.entries()){
      const [role,received,intercepted]=calls[j];
      require(keys(q,["role","action","id","intercepted","sourceVerified","streamTimeVerified","coordinatesFinite","localCoordinatesMatched"])&&q.role===role&&q.action===received&&q.id===id&&q.intercepted===intercepted,"callback order");
      require(q.sourceVerified===true&&q.streamTimeVerified===true&&q.coordinatesFinite===true,"callback identity");
      require(q.localCoordinatesMatched===(received!==3),"observed coordinate match");
      callbackCount++;if(received===3)cancelCount++;else positionalMatches++;
    }
  }
  require(callbackCount===12&&positionalMatches===11&&cancelCount===1,"callback totals");
  const checkpoints=[[0,0,3],[2,1,2],[3,2,2],[5,0,1],[6,1,2],[7,0,2]];
  require(Array.isArray(app.displayObservations)&&app.displayObservations.length===6,"display inventory");
  for(const [i,d] of app.displayObservations.entries()){
    const [step,mask,samples]=checkpoints[i];
    require(keys(d,["step","mask","samples","matchPoints","priorMarkerPoints","verified"])&&d.step===step&&d.mask===mask&&d.samples===samples&&d.matchPoints===36&&d.priorMarkerPoints===0&&d.verified===true,"display evidence");
  }
  return {archivedRecordsChecked:1,run:r.run,acceptedIngressEvents:7,actualCallbacks:callbackCount,positionalCallbacksMatched:positionalMatches,frameworkChildCancels:1,injectedCancels:0,cancelCoordinatesFinite:true,cancelLocalCoordinatesMatched:false,triggerMoveDeliveredToParentOnTouch:false,childUpAfterIntercept:false,parentMoveAndUpVerified:true,freshChildDownUpVerified:true,finalActiveMask:0,displayCheckpoints:6,matchingColorPoints:216,priorMarkerPoints:0,windowManagerCancellationVerified:false,physicalTouchVerified:false,nativeArm64RuntimeVerified:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkInterceptArchiveNegatives(r){
  const cases=[
    ["archive identity",x=>x.job=0],
    ["archive identity",x=>x.aggregate.sourceRevision="wrong"],
    ["scope",x=>x.aggregate.explicitCancelInjected=true],
    ["scope",x=>x.aggregate.windowManagerCancellationVerified=true],
    ["scope",x=>x.aggregate.physicalTouchVerified=true],
    ["scope",x=>x.aggregate.gameInputInjected=true],
    ["scope",x=>x.aggregate.nativeArm64Verified=true],
    ["scope",x=>x.aggregate.sharedGameplayVerified=true],
    ["result summary",x=>x.aggregate.instrumentationResultCode=0],
    ["result summary",x=>x.aggregate.frameworkChildCancelVerified=false],
    ["result summary",x=>x.aggregate.freshChildGestureVerified=false],
    ["result summary",x=>x.aggregate.displayCheckpointsVerified=5],
    ["runtime identity",x=>x.aggregate.runtimeDiagnostic.launcherElfMachine=183],
    ["intercept self-test",x=>x.oracleSelfTest.negativeControlsRejected=48],
    ["intercept self-test",x=>x.oracleSelfTest.triggerMoveNotParentDelivery=false],
    ["inventory self-test",x=>x.inventorySelfTest.missingOrAmbiguousDataRejected=false],
    ["SDK admission policy",x=>x.aggregate.publicSdkInventory.previousBundledInstallRepeated=true],
    ["existing SDK packages",x=>x.aggregate.publicSdkInventory.packages["platforms;android-35"].install={attempted:true}],
    ["system image admission",x=>x.aggregate.publicSdkInventory.finalInventory["system-images;android-35;google_apis;x86_64"].initialDataLayout="raw"],
    ["guest identity",x=>x.aggregate.guestIdentity.kernel="aarch64"],
    ["application identity",x=>x.aggregate.application.stableOwnedHierarchy=false],
    ["application identity",x=>x.aggregate.application.processNameVerified=false],
    ["application identity",x=>x.aggregate.application.viewWidth=827],
    ["application accounting",x=>x.aggregate.application.injectedCancelCount=1],
    ["application accounting",x=>x.aggregate.application.childUps=2],
    ["application accounting",x=>x.aggregate.application.parentUps=0],
    ["application accounting",x=>x.aggregate.application.activeMask=1],
    ["event inventory",x=>x.aggregate.application.events.pop()],
    ["ingress transition",x=>x.aggregate.application.events[2].injectedAction=3],
    ["ingress transition",x=>x.aggregate.application.events[2].afterMask=3],
    ["ingress transition",x=>x.aggregate.application.events[0].handled=false],
    ["ingress transition",x=>x.aggregate.application.events[5].id=3],
    ["per-event counters",x=>x.aggregate.application.events[2].childCancels=0],
    ["per-event counters",x=>x.aggregate.application.events[4].childUps=1],
    ["per-event counters",x=>x.aggregate.application.events[3].parentMoves=0],
    ["callback count",x=>x.aggregate.application.events[2].callbacks.push(x.aggregate.application.events[3].callbacks[0])],
    ["callback count",x=>x.aggregate.application.events[2].callbacks.pop()],
    ["callback order",x=>x.aggregate.application.events[2].callbacks.reverse()],
    ["callback order",x=>x.aggregate.application.events[2].callbacks[0].intercepted=false],
    ["callback order",x=>x.aggregate.application.events[2].callbacks[1].action=2],
    ["callback order",x=>x.aggregate.application.events[4].callbacks[0].role="child"],
    ["callback order",x=>x.aggregate.application.events[6].callbacks[1].id=3],
    ["callback identity",x=>x.aggregate.application.events[2].callbacks[1].sourceVerified=false],
    ["callback identity",x=>x.aggregate.application.events[2].callbacks[1].streamTimeVerified=false],
    ["callback identity",x=>x.aggregate.application.events[2].callbacks[1].coordinatesFinite=false],
    ["observed coordinate match",x=>x.aggregate.application.events[2].callbacks[1].localCoordinatesMatched=true],
    ["observed coordinate match",x=>x.aggregate.application.events[1].callbacks[1].localCoordinatesMatched=false],
    ["display inventory",x=>x.aggregate.application.displayObservations.pop()],
    ["display evidence",x=>x.aggregate.application.displayObservations[2].matchPoints=35],
    ["display evidence",x=>x.aggregate.application.displayObservations[2].priorMarkerPoints=1],
    ["display evidence",x=>x.aggregate.application.displayObservations[4].mask=0],
    ["display evidence",x=>x.aggregate.application.displayObservations[5].samples=0],
    ["display evidence",x=>x.aggregate.application.displayObservations[5].verified=false]
  ];
  let rejected=0;
  for(const [why,mutate] of cases){
    const copy=JSON.parse(JSON.stringify(r));mutate(copy);let err;
    try{verifyInterceptArchive(copy)}catch(e){err=e}
    if(err?.message!=="INTERCEPT: "+why)throw Error("INTERCEPT mutation did not reject: "+why+" / "+err?.message);
    rejected++;
  }
  return rejected;
}

const interceptRecord=JSON.parse(readFileSync(new URL("./evidence/47573296387.json",import.meta.url),"utf8"));
const interceptArchive=verifyInterceptArchive(interceptRecord);
const interceptNegatives=checkInterceptArchiveNegatives(interceptRecord);
// Batch 21: preserve actual process pair, binding callbacks, late reply, and unchanged accepted state.
function verifyIpcArchive(r){
  const require=(ok,why)=>{if(!ok)throw Error("IPC: "+why)};
  const a=r?.aggregate,t=r?.oracleSelfTest,s=r?.inventorySelfTest;
  require(r?.run===47575186166&&r.job===145846770888&&r.sourceRevision==="3bbd2fd846da6752c9769689df4e18649cf8232d"&&a?.run===String(r.run)&&a.sourceRevision===r.sourceRevision&&a.schema===1&&a.evidenceKind==="owned_single_x86_64_app_bound_service_retirement","archive identity");
  require(["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified","physicalPhonePairVerified","nativeArm64Verified","vulkanPresentationVerified","physicalDisplayVerified","screenshotsRetained","binderDeathVerified","serviceRestartVerified","serviceProcessExitVerified","externalServiceContacted","gameIpcTested"].every(k=>a[k]===false),"scope");
  require(["syntheticApkBuilt","syntheticApkInstalled","initialReplyVerified","deferredAckVerified","freshBindingReplyVerified","retiredReplyRejectedVerified","allBindingsReleasedVerified","hostProcessPairVerified","boundServiceRetirementVerified","appResultObserved","probeCompleted"].every(k=>a[k]===true)&&a.instrumentationResultCode===-1&&a.failureStage===undefined&&a.outcome==="same_uid_cross_process_messenger_retired_binding_reply_rejected_verified","result summary");
  require(a.emulatorVersion==="37.3.10"&&a.accelerationUsable===true&&a.emulatorProvisionExitCode===0&&a.runtimeDiagnostic?.sdkLauncherSelected===true&&a.runtimeDiagnostic?.launcherElfMachine===62&&a.runtimeDiagnostic?.sdkPackageVersion===a.emulatorVersion&&a.runtimeDiagnostic?.runtimeBannerVersion===a.emulatorVersion&&a.runtimeDiagnostic?.versionExitCode===0&&a.libpulseRepair?.attempted===true&&a.libpulseRepair?.installAttempted===true&&a.libpulseRepair?.verified===true&&a.runtimeDiagnostic?.libpulseCheck?.before?.status==="missing"&&a.runtimeDiagnostic?.libpulseCheck?.after?.status==="resolved","runtime identity");
  require(t?.oracleSelfTestPassed===true&&t.negativeControlsRejected===50&&t.bindReturnWithoutCallbackRejected===true&&t.unboundWithoutObservedStaleReplyNotPromoted===true&&t.sameUidDistinctProcessEvidenceRequired===true&&t.staleReplyMutationRejected===true,"IPC self-test");
  require(s?.inventoryOraclePassed===true&&s.noBundledRetry===true&&s.incompletePackageRejected===true&&s.missingPackageFailureStops===true&&s.rawSdkOutputRetained===false&&s.initialDataLayoutOraclePassed===true&&s.missingOrAmbiguousDataRejected===true,"inventory self-test");
  const platform="platforms;android-35",tools="build-tools;35.0.0",image="system-images;android-35;google_apis;x86_64",inv=a.publicSdkInventory,p=inv?.packages,fin=inv?.finalInventory;
  const keys=(v,ks)=>v&&typeof v==="object"&&!Array.isArray(v)&&Object.keys(v).sort().join(",")===[...ks].sort().join(",");
  const equal=(x,y)=>JSON.stringify(x)===JSON.stringify(y);
  const empty=x=>Array.isArray(x)&&x.length===0;
  const present=(v,rev,jar,layout)=>v?.state==="present"&&v.metadataMatches===true&&v.revision?.join(",")===rev&&empty(v.missingRequiredFiles)&&empty(v.nonExecutableTools)&&v.platformJarReadable===jar&&v.initialDataLayout===layout;
  require(inv?.policy==="inventory_first_verified_initial_data_layout_no_retry"&&inv.previousBundledInstallRepeated===false&&inv.availableGiBAtStart===83&&inv.outcome==="existing_and_individually_verified_packages"&&a.publicSdkInstallExitCode===undefined&&keys(p,[platform,tools,image])&&keys(fin,[platform,tools,image]),"SDK admission policy");
  require(p[platform].install===null&&p[platform].after===null&&present(p[platform].before,"2,0,0",true,null)&&present(fin[platform],"2,0,0",true,null)&&p[tools].install===null&&p[tools].after===null&&present(p[tools].before,"35,0,0",null,null)&&present(fin[tools],"35,0,0",null,null),"existing SDK packages");
  const x=p[image];
  require(x.before?.state==="absent"&&x.before.metadataMatches===false&&x.before.revision===null&&x.before.initialDataLayout===null&&x.install?.attempted===true&&x.install.exitCode===0&&empty(x.install.categories)&&present(x.after,"9,0,0",null,"official_empty_data_marker")&&present(fin[image],"9,0,0",null,"official_empty_data_marker"),"system image admission");
  require(a.guestIdentity?.abi==="x86_64"&&a.guestIdentity.kernel==="x86_64"&&a.guestIdentity.api===35&&a.guestIdentity.bootRuntimeMatches===true,"guest identity");
  const app=a.application,host=a.hostProcesses,uid=10209,client=2012,service=2054;
  require(keys(app,["boundary","outcome","clientIdentityVerified","clientUid","clientPid","servicePid","connectedCount","unbindCount","sendCount","unexpected","connectionFailures","staleRejected","cleanupVerified","activeGeneration","finalState","trace","replies"])&&app.boundary==="complete"&&app.outcome==="pass"&&app.clientIdentityVerified===true&&app.clientUid===uid&&app.clientPid===client&&app.servicePid===service&&client!==service,"client and service identity");
  require(keys(host,["samples","pairSamples","observedPairs","inventoryValid"])&&host.inventoryValid===true&&host.samples===14&&host.pairSamples===11&&equal(host.observedPairs,[[client,service]]),"independent process inventory");
  require(app.connectedCount===3&&app.unbindCount===3&&app.sendCount===5&&app.unexpected===0&&app.connectionFailures===0&&app.staleRejected===1&&app.cleanupVerified===true&&app.activeGeneration===0,"connection and cleanup accounting");
  const trace=["bind_keeper_returned","connected_keeper","bind_a_returned","connected_a","activate_a","send_a_value","reply_a_value","send_a_hold","reply_a_held_ack","retire_a","unbind_a_returned","bind_b_returned","connected_b","activate_b","send_b_value","reply_b_value","send_b_release","reply_a_late","send_b_confirm","reply_b_confirm_ack","retire_b","unbind_b_returned","unbind_keeper_returned"];
  require(equal(app.trace,trace),"connection and reply trace");
  const state=(generation,nonce,value,acceptedCount)=>({generation,nonce,value,acceptedCount});
  const first=state(1,1011,111,1),second=state(2,2021,222,2),states=[state(0,0,0,0),first,first,second,second,second];
  const plan=[[11,1,1011,1,1,111,1,false,"accept"],[12,1,1012,2,2,0,1,false,"ack"],[11,2,2021,3,3,222,2,false,"accept"],[13,1,1012,2,4,999,2,true,"reject_retired"],[14,2,2023,5,5,0,2,false,"ack"]];
  const fields=["kind","endpointGeneration","generation","nonce","ordinal","sequence","value","senderUid","serviceUid","servicePid","clientPidEcho","serviceIdentityVerified","serviceVerifiedRequestUid","sameServiceInstance","activeGeneration","ownerUnbound","before","decision","after"];
  require(Array.isArray(app.replies)&&app.replies.length===5,"reply inventory");
  for(const [i,q] of app.replies.entries()){
    const [kind,g,nonce,ordinal,seq,value,active,unbound,decision]=plan[i];
    require(keys(q,fields)&&q.kind===kind&&q.endpointGeneration===g&&q.generation===g&&q.nonce===nonce&&q.ordinal===ordinal&&q.sequence===seq&&q.value===value&&q.activeGeneration===active&&q.ownerUnbound===unbound&&q.decision===decision,"reply owner and order");
    require(q.senderUid===uid&&q.serviceUid===uid&&q.servicePid===service&&q.clientPidEcho===client&&q.serviceIdentityVerified===true&&q.serviceVerifiedRequestUid===true&&q.sameServiceInstance===true,"reply identity");
    require(equal(q.before,states[i])&&equal(q.after,states[i+1]),"accepted state transition");
  }
  require(equal(app.finalState,second)&&app.replies[3].value===999&&equal(app.replies[3].before,app.replies[3].after),"final accepted state");
  return {archivedRecordsChecked:1,run:r.run,sameUid:true,distinctProcesses:2,hostProcessPairSamples:11,hostInventorySamples:14,actualConnectedCallbacks:3,unbindReturns:3,requests:5,replies:5,acceptedValues:2,retiredRepliesObserved:1,retiredRepliesRejected:1,finalAcceptedGeneration:2,finalAcceptedValue:222,retiredReplyValue:999,oldReplyChangedAcceptedState:false,allOwnedBindingsReleased:true,binderDeathVerified:false,serviceRestartVerified:false,serviceProcessExitVerified:false,nativeArm64RuntimeVerified:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkIpcArchiveNegatives(r){
  const cases=[
    ["archive identity",x=>x.job=0],
    ["archive identity",x=>x.aggregate.sourceRevision="wrong"],
    ["scope",x=>x.aggregate.binderDeathVerified=true],
    ["scope",x=>x.aggregate.serviceRestartVerified=true],
    ["scope",x=>x.aggregate.serviceProcessExitVerified=true],
    ["scope",x=>x.aggregate.externalServiceContacted=true],
    ["scope",x=>x.aggregate.gameIpcTested=true],
    ["scope",x=>x.aggregate.nativeArm64Verified=true],
    ["scope",x=>x.aggregate.sharedGameplayVerified=true],
    ["result summary",x=>x.aggregate.instrumentationResultCode=0],
    ["result summary",x=>x.aggregate.retiredReplyRejectedVerified=false],
    ["result summary",x=>x.aggregate.hostProcessPairVerified=false],
    ["runtime identity",x=>x.aggregate.runtimeDiagnostic.launcherElfMachine=183],
    ["IPC self-test",x=>x.oracleSelfTest.negativeControlsRejected=49],
    ["IPC self-test",x=>x.oracleSelfTest.unboundWithoutObservedStaleReplyNotPromoted=false],
    ["inventory self-test",x=>x.inventorySelfTest.missingOrAmbiguousDataRejected=false],
    ["SDK admission policy",x=>x.aggregate.publicSdkInventory.previousBundledInstallRepeated=true],
    ["existing SDK packages",x=>x.aggregate.publicSdkInventory.packages["platforms;android-35"].install={attempted:true}],
    ["system image admission",x=>x.aggregate.publicSdkInventory.finalInventory["system-images;android-35;google_apis;x86_64"].initialDataLayout="raw"],
    ["guest identity",x=>x.aggregate.guestIdentity.kernel="aarch64"],
    ["client and service identity",x=>x.aggregate.application.clientIdentityVerified=false],
    ["client and service identity",x=>x.aggregate.application.servicePid=2012],
    ["client and service identity",x=>x.aggregate.application.clientUid=10210],
    ["independent process inventory",x=>x.aggregate.hostProcesses.pairSamples=1],
    ["independent process inventory",x=>x.aggregate.hostProcesses.inventoryValid=false],
    ["independent process inventory",x=>x.aggregate.hostProcesses.observedPairs.push([2012,2055])],
    ["independent process inventory",x=>x.aggregate.hostProcesses.observedPairs=[[2054,2012]]],
    ["connection and cleanup accounting",x=>x.aggregate.application.connectedCount=2],
    ["connection and cleanup accounting",x=>x.aggregate.application.unbindCount=2],
    ["connection and cleanup accounting",x=>x.aggregate.application.sendCount=4],
    ["connection and cleanup accounting",x=>x.aggregate.application.staleRejected=0],
    ["connection and cleanup accounting",x=>x.aggregate.application.cleanupVerified=false],
    ["connection and cleanup accounting",x=>x.aggregate.application.activeGeneration=2],
    ["connection and cleanup accounting",x=>x.aggregate.application.connectionFailures=1],
    ["connection and reply trace",x=>x.aggregate.application.trace.splice(3,1)],
    ["connection and reply trace",x=>x.aggregate.application.trace.splice(10,1)],
    ["connection and reply trace",x=>x.aggregate.application.trace[17]="reply_b_confirm_ack"],
    ["connection and reply trace",x=>{const t=x.aggregate.application.trace;[t[15],t[17]]=[t[17],t[15]]}],
    ["reply inventory",x=>x.aggregate.application.replies.pop()],
    ["reply owner and order",x=>x.aggregate.application.replies[3].ownerUnbound=false],
    ["reply owner and order",x=>x.aggregate.application.replies[3].endpointGeneration=2],
    ["reply owner and order",x=>x.aggregate.application.replies[3].decision="accept"],
    ["reply owner and order",x=>x.aggregate.application.replies[3].activeGeneration=1],
    ["reply owner and order",x=>x.aggregate.application.replies[4].nonce=2022],
    ["reply owner and order",x=>x.aggregate.application.replies[3].sequence=3],
    ["reply owner and order",x=>x.aggregate.application.replies[3].value=222],
    ["reply identity",x=>x.aggregate.application.replies[2].senderUid=10210],
    ["reply identity",x=>x.aggregate.application.replies[3].sameServiceInstance=false],
    ["reply identity",x=>x.aggregate.application.replies[3].serviceVerifiedRequestUid=false],
    ["reply identity",x=>x.aggregate.application.replies[4].servicePid=2055],
    ["reply identity",x=>x.aggregate.application.replies[4].clientPidEcho=2054],
    ["accepted state transition",x=>x.aggregate.application.replies[1].after.value=999],
    ["accepted state transition",x=>x.aggregate.application.replies[3].after.value=999],
    ["accepted state transition",x=>x.aggregate.application.replies[3].after.acceptedCount=3],
    ["accepted state transition",x=>x.aggregate.application.replies[4].before.generation=1],
    ["final accepted state",x=>x.aggregate.application.finalState.value=999]
  ];
  let rejected=0;
  for(const [why,mutate] of cases){
    const copy=JSON.parse(JSON.stringify(r));mutate(copy);let err;
    try{verifyIpcArchive(copy)}catch(e){err=e}
    if(err?.message!=="IPC: "+why)throw Error("IPC mutation did not reject: "+why+" / "+err?.message);
    rejected++;
  }
  return rejected;
}

const ipcRecord=JSON.parse(readFileSync(new URL("./evidence/47575186166.json",import.meta.url),"utf8"));
const ipcArchive=verifyIpcArchive(ipcRecord);
const ipcNegatives=checkIpcArchiveNegatives(ipcRecord);
// Batch 22: preserve observed non-shared EGL generations, exact pixel oracles and explicit retirement.
function verifyEglArchive(r){
  const req=(ok,why)=>{if(!ok)throw Error("EGL: "+why)};
  const a=r?.aggregate,t=r?.oracleSelfTest,s=r?.inventorySelfTest;
  const eq=(x,y)=>JSON.stringify(x)===JSON.stringify(y);
  const keys=(v,ks)=>v&&typeof v==="object"&&!Array.isArray(v)&&eq(Object.keys(v).sort(),[...ks].sort());
  const all=(v,ks,value)=>ks.every(k=>v?.[k]===value);
  const digests=["f244dc2a7a61960cbad1f603961e4f324ec4f444367ca589744b3e60531f22e9","bfae1f8d944bf3e853321a919d2258c2ede7bf65e92976b2c8496a65f7255300"];
  req(r?.run===47577190788&&r.job===145853124728&&r.sourceRevision==="da044b506850bcc4fe3d9f1c312c3a2c83e3a966"&&a?.run===String(r.run)&&a.sourceRevision===r.sourceRevision&&a.schema===1&&a.evidenceKind==="owned_single_x86_64_app_egl_context_retirement","archive identity");
  req(all(a,["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified","physicalPhonePairVerified","nativeArm64Verified","vulkanPresentationVerified","physicalDisplayVerified","screenshotsRetained","windowPresentationVerified","composedDisplayVerified","spontaneousContextLossVerified","gpuMemoryReclamationVerified","hardwareGpuVerified","rawPixelsRetained","gameRendererTested"],false),"scope");
  req(all(a,["syntheticApkBuilt","syntheticApkInstalled","firstTexturedDrawVerified","firstContextRetired","freshNamespaceVerified","secondTexturedDrawVerified","secondContextRetired","displayThreadRetirementVerified","eglContextRecreationVerified","appResultObserved","probeCompleted"],true)&&a.instrumentationResultCode===-1&&a.failureStage===undefined&&a.outcome==="two_nonshared_egl_context_textured_draws_and_explicit_retirement_verified","result summary");
  req(a.emulatorVersion==="37.3.10"&&a.accelerationUsable===true&&a.emulatorProvisionExitCode===0&&a.runtimeDiagnostic?.sdkLauncherSelected===true&&a.runtimeDiagnostic?.launcherElfMachine===62&&a.runtimeDiagnostic?.sdkPackageVersion===a.emulatorVersion&&a.runtimeDiagnostic?.runtimeBannerVersion===a.emulatorVersion&&a.runtimeDiagnostic?.versionExitCode===0&&all(a.libpulseRepair,["attempted","installAttempted","verified"],true)&&a.runtimeDiagnostic?.libpulseCheck?.before?.status==="missing"&&a.runtimeDiagnostic?.libpulseCheck?.after?.status==="resolved","runtime identity");
  req(t?.negativeControlsRejected===55&&all(t,["oracleSelfTestPassed","secondContextRequiresFirstRetirement","freshNamespaceRequired","exactIndependentDigestRequired","drawWithoutRetirementNotPromoted"],true)&&eq(t.expectedDigests,digests),"EGL self-test");
  req(all(s,["inventoryOraclePassed","noBundledRetry","incompletePackageRejected","missingPackageFailureStops","initialDataLayoutOraclePassed","missingOrAmbiguousDataRejected"],true)&&s.rawSdkOutputRetained===false,"inventory self-test");
  const platform="platforms;android-35",tools="build-tools;35.0.0",image="system-images;android-35;google_apis;x86_64",inv=a.publicSdkInventory,p=inv?.packages,fin=inv?.finalInventory;
  const empty=v=>Array.isArray(v)&&v.length===0;
  const present=(v,rev,jar,layout)=>v?.state==="present"&&v.metadataMatches===true&&eq(v.revision,rev)&&empty(v.missingRequiredFiles)&&empty(v.nonExecutableTools)&&v.platformJarReadable===jar&&v.initialDataLayout===layout;
  req(inv?.policy==="inventory_first_verified_initial_data_layout_no_retry"&&inv.previousBundledInstallRepeated===false&&inv.availableGiBAtStart===87&&inv.outcome==="existing_and_individually_verified_packages"&&a.publicSdkInstallExitCode===undefined&&keys(p,[platform,tools,image])&&keys(fin,[platform,tools,image]),"SDK admission policy");
  req(p[platform].install===null&&p[platform].after===null&&present(p[platform].before,[2,0,0],true,null)&&present(fin[platform],[2,0,0],true,null)&&p[tools].install===null&&p[tools].after===null&&present(p[tools].before,[35,0,0],null,null)&&present(fin[tools],[35,0,0],null,null),"existing SDK packages");
  const x=p[image];
  req(x.before?.state==="absent"&&x.before.metadataMatches===false&&x.before.revision===null&&x.before.initialDataLayout===null&&x.install?.attempted===true&&x.install.exitCode===0&&empty(x.install.categories)&&present(x.after,[9,0,0],null,"official_empty_data_marker")&&present(fin[image],[9,0,0],null,"official_empty_data_marker"),"system image admission");
  req(a.guestIdentity?.abi==="x86_64"&&a.guestIdentity.kernel==="x86_64"&&a.guestIdentity.api===35&&a.guestIdentity.bootRuntimeMatches===true,"guest identity");
  const app=a.application,flags=["appIdentityVerified","initialNoCurrent","displayInitialized","apiBound","pbufferConfig","es2Config","configVerified","displayTerminated","threadReleased","finalNoCurrent"];
  req(keys(app,[...flags,"boundary","outcome","generations","eglMajor","eglMinor","rgbaBits","sampleBuffers","eglError"])&&app.boundary==="complete"&&app.outcome==="pass"&&all(app,flags.slice(0,7),true)&&app.eglMajor===1&&app.eglMinor===4&&eq(app.rgbaBits,[8,8,8,8])&&app.sampleBuffers===0,"EGL config");
  req(all(app,flags.slice(7),true)&&app.eglError===12288,"display thread retirement");
  const gflags=["noShareRequested","contextCreated","surfaceCreated","currentVerified","dimensionsVerified","vertexCompiled","fragmentCompiled","programLinked","textureUploaded","drawReturned","readbackReturned","liveObjectsBeforeRetirement","drawVerified","unbindReturned","noCurrentAfterUnbind","surfaceDestroyed","contextDestroyed","retired"];
  req(Array.isArray(app.generations)&&app.generations.length===2,"generation inventory");
  for(let i=0;i<2;i++){
    const g=app.generations[i];
    req(keys(g,[...gflags,"generation","stage","outcome","priorObjectsAbsent","clientVersion","glMajor","glMinor","width","height","eglError","glError","quadrantMatches","otherPixels","previousPalettePixels","sha256"])&&g.generation===i+1&&g.stage==="complete"&&g.outcome==="pass"&&all(g,gflags.slice(0,5),true)&&g.clientVersion===3&&g.glMajor===3&&g.glMinor===0&&g.width===32&&g.height===32,"generation identity");
    req(g.priorObjectsAbsent===(i===0?null:true),"fresh namespace");
    req(all(g,gflags.slice(5,13),true)&&g.glError===0,"textured draw");
    req(eq(g.quadrantMatches,[256,256,256,256])&&g.otherPixels===0&&g.previousPalettePixels===(i===0?-1:0)&&g.sha256===digests[i],"pixel oracle");
    req(all(g,gflags.slice(13),true)&&g.eglError===12288,"ordered context retirement");
  }
  return {archivedRecordsChecked:1,run:r.run,contextGenerations:2,nonSharedContexts:2,contextRetirements:2,exactReadbackPixels:2048,otherPixels:0,previousPalettePixelsSecondGeneration:0,independentDigestsMatched:2,freshNamespaceVerified:true,eglVersion:"1.4",observedGlesVersion:"3.0",displayThreadRetirementVerified:true,windowPresentationVerified:false,spontaneousContextLossVerified:false,gpuMemoryReclamationVerified:false,nativeArm64RuntimeVerified:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkEglArchiveNegatives(r){
  const cases=[
    ["archive identity",x=>x.job=0],["archive identity",x=>x.aggregate.sourceRevision="wrong"],
    ...["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","windowPresentationVerified","composedDisplayVerified","spontaneousContextLossVerified","gpuMemoryReclamationVerified","hardwareGpuVerified","rawPixelsRetained","gameRendererTested"].map(k=>["scope",x=>x.aggregate[k]=true]),
    ...["firstTexturedDrawVerified","firstContextRetired","freshNamespaceVerified","secondTexturedDrawVerified","secondContextRetired","displayThreadRetirementVerified","eglContextRecreationVerified","appResultObserved","probeCompleted"].map(k=>["result summary",x=>x.aggregate[k]=false]),
    ["result summary",x=>x.aggregate.instrumentationResultCode=0],
    ["runtime identity",x=>x.aggregate.runtimeDiagnostic.launcherElfMachine=183],["runtime identity",x=>x.aggregate.accelerationUsable=false],
    ["EGL self-test",x=>x.oracleSelfTest.negativeControlsRejected=54],["EGL self-test",x=>x.oracleSelfTest.secondContextRequiresFirstRetirement=false],["EGL self-test",x=>x.oracleSelfTest.expectedDigests.reverse()],
    ["inventory self-test",x=>x.inventorySelfTest.missingOrAmbiguousDataRejected=false],
    ["SDK admission policy",x=>x.aggregate.publicSdkInventory.previousBundledInstallRepeated=true],
    ["existing SDK packages",x=>x.aggregate.publicSdkInventory.packages["platforms;android-35"].install={attempted:true}],
    ["system image admission",x=>x.aggregate.publicSdkInventory.finalInventory["system-images;android-35;google_apis;x86_64"].initialDataLayout="raw"],
    ["guest identity",x=>x.aggregate.guestIdentity.kernel="aarch64"],
    ...["appIdentityVerified","initialNoCurrent","displayInitialized","apiBound","pbufferConfig","es2Config","configVerified"].map(k=>["EGL config",x=>x.aggregate.application[k]=false]),
    ["EGL config",x=>x.aggregate.application.rgbaBits=[8,8,8,0]],["EGL config",x=>x.aggregate.application.sampleBuffers=1],
    ...["displayTerminated","threadReleased","finalNoCurrent"].map(k=>["display thread retirement",x=>x.aggregate.application[k]=false]),
    ["generation inventory",x=>x.aggregate.application.generations.pop()],
    ["generation identity",x=>x.aggregate.application.generations.reverse()],
    ["generation identity",x=>x.aggregate.application.generations[1].generation=1],
    ["generation identity",x=>x.aggregate.application.generations[1].clientVersion=2],
    ["generation identity",x=>x.aggregate.application.generations[1].width=31],
    ["fresh namespace",x=>x.aggregate.application.generations[0].priorObjectsAbsent=true],
    ["fresh namespace",x=>x.aggregate.application.generations[1].priorObjectsAbsent=false],
    ["fresh namespace",x=>x.aggregate.application.generations[1].priorObjectsAbsent=null],
    ["pixel oracle",x=>x.aggregate.application.generations[1].previousPalettePixels=1],
    ["pixel oracle",x=>x.aggregate.application.generations[0].previousPalettePixels=0],
    ["pixel oracle",x=>x.aggregate.application.generations[1].sha256=x.aggregate.application.generations[0].sha256],
    ["pixel oracle",x=>x.aggregate.application.generations[0].quadrantMatches[0]=255],
    ["pixel oracle",x=>x.aggregate.application.generations[1].otherPixels=1],
    ["textured draw",x=>x.aggregate.application.generations[1].glError=1282],
    ["ordered context retirement",x=>x.aggregate.application.generations[0].eglError=12294]
  ];
  for(let i=0;i<2;i++){
    for(const k of ["noShareRequested","contextCreated","surfaceCreated","currentVerified","dimensionsVerified"])cases.push(["generation identity",x=>x.aggregate.application.generations[i][k]=false]);
    for(const k of ["vertexCompiled","fragmentCompiled","programLinked","textureUploaded","drawReturned","readbackReturned","liveObjectsBeforeRetirement","drawVerified"])cases.push(["textured draw",x=>x.aggregate.application.generations[i][k]=false]);
    for(const k of ["unbindReturned","noCurrentAfterUnbind","surfaceDestroyed","contextDestroyed","retired"])cases.push(["ordered context retirement",x=>x.aggregate.application.generations[i][k]=false]);
  }
  let rejected=0;
  for(const [why,mutate] of cases){
    const copy=JSON.parse(JSON.stringify(r));mutate(copy);let err;
    try{verifyEglArchive(copy)}catch(e){err=e}
    if(err?.message!=="EGL: "+why)throw Error("EGL mutation did not reject: "+why+" / "+err?.message);
    rejected++;
  }
  return rejected;
}

const eglRecord=JSON.parse(readFileSync(new URL("./evidence/47577190788.json",import.meta.url),"utf8"));
const eglArchive=verifyEglArchive(eglRecord);
const eglNegatives=checkEglArchiveNegatives(eglRecord);
// Batch 23: retain exact observed relative event timing and explicit callback retirement.
function verifyFrameArchive(r){
  const req=(ok,why)=>{if(!ok)throw Error("FRAME: "+why)};
  const a=r?.aggregate,t=r?.oracleSelfTest,s=r?.inventorySelfTest;
  const eq=(x,y)=>JSON.stringify(x)===JSON.stringify(y);
  const keys=(v,ks)=>v&&typeof v==="object"&&!Array.isArray(v)&&eq(Object.keys(v).sort(),[...ks].sort());
  const all=(v,ks,value)=>ks.every(k=>v?.[k]===value);
  req(r?.run===47579854916&&r.job===145861593419&&r.sourceRevision==="9a5a53cadecce41075dba0c1dbe36fd4e3c626f9"&&a?.run===String(r.run)&&a.sourceRevision===r.sourceRevision&&a.schema===1&&a.evidenceKind==="owned_single_x86_64_app_frame_callback_retirement","archive identity");
  req(all(a,["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified","physicalPhonePairVerified","nativeArm64Verified","vulkanPresentationVerified","physicalDisplayVerified","screenshotsRetained","actualRenderedFramesVerified","fpsVerified","gameSchedulerTested","windowPresentationVerified","rawFrameTimestampsRetained"],false),"scope");
  req(all(a,["syntheticApkBuilt","syntheticApkInstalled","frameCallbackRetirementVerified","delayedControlObserved","freshChainVerified","appResultObserved","probeCompleted"],true)&&a.instrumentationResultCode===-1&&a.failureStage===undefined&&a.outcome==="main_looper_delayed_frame_callback_removed_control_and_fresh_chain_verified","result summary");
  req(a.emulatorVersion==="37.3.10"&&a.accelerationUsable===true&&a.emulatorProvisionExitCode===0&&a.runtimeDiagnostic?.sdkLauncherSelected===true&&a.runtimeDiagnostic?.launcherElfMachine===62&&a.runtimeDiagnostic?.sdkPackageVersion===a.emulatorVersion&&a.runtimeDiagnostic?.runtimeBannerVersion===a.emulatorVersion&&a.runtimeDiagnostic?.versionExitCode===0&&all(a.libpulseRepair,["attempted","installAttempted","verified"],true)&&a.runtimeDiagnostic?.libpulseCheck?.before?.status==="missing"&&a.runtimeDiagnostic?.libpulseCheck?.after?.status==="resolved","runtime identity");
  req(t?.negativeControlsRejected===43&&all(t,["oracleSelfTestPassed","matchedDelayedControlRequired","cancellationBeforeDueRequired","eitherControlB1OrderingAccepted","lateOldCallbackRejected","partialNotPromoted"],true),"frame self-test");
  req(all(s,["inventoryOraclePassed","noBundledRetry","incompletePackageRejected","missingPackageFailureStops","initialDataLayoutOraclePassed","missingOrAmbiguousDataRejected"],true)&&s.rawSdkOutputRetained===false,"inventory self-test");
  const platform="platforms;android-35",tools="build-tools;35.0.0",image="system-images;android-35;google_apis;x86_64",inv=a.publicSdkInventory,p=inv?.packages,fin=inv?.finalInventory;
  const empty=v=>Array.isArray(v)&&v.length===0;
  const present=(v,rev,jar,layout)=>v?.state==="present"&&v.metadataMatches===true&&eq(v.revision,rev)&&empty(v.missingRequiredFiles)&&empty(v.nonExecutableTools)&&v.platformJarReadable===jar&&v.initialDataLayout===layout;
  req(inv?.policy==="inventory_first_verified_initial_data_layout_no_retry"&&inv.previousBundledInstallRepeated===false&&inv.availableGiBAtStart===87&&inv.outcome==="existing_and_individually_verified_packages"&&a.publicSdkInstallExitCode===undefined&&keys(p,[platform,tools,image])&&keys(fin,[platform,tools,image]),"SDK admission policy");
  req(p[platform].install===null&&p[platform].after===null&&present(p[platform].before,[2,0,0],true,null)&&present(fin[platform],[2,0,0],true,null)&&p[tools].install===null&&p[tools].after===null&&present(p[tools].before,[35,0,0],null,null)&&present(fin[tools],[35,0,0],null,null),"existing SDK packages");
  const x=p[image];
  req(x.before?.state==="absent"&&x.before.metadataMatches===false&&x.before.revision===null&&x.before.initialDataLayout===null&&x.install?.attempted===true&&x.install.exitCode===0&&empty(x.install.categories)&&present(x.after,[9,0,0],null,"official_empty_data_marker")&&present(fin[image],[9,0,0],null,"official_empty_data_marker"),"system image admission");
  req(a.guestIdentity?.abi==="x86_64"&&a.guestIdentity.kernel==="x86_64"&&a.guestIdentity.api===35&&a.guestIdentity.bootRuntimeMatches===true,"guest identity");
  const app=a.application,flags=["identityVerified","mainThreadOnly","sameChoreographer","postedA","postedOld","postedControl","removedOld","postedB","postedFinal","cleanupReturned","reachedFinal"],counts=["aCount","bCount","controlCount","finalCount","oldCount","unexpected"],times=["delayMs","quietTargetMs","delayedPostMs","removedMs","finalPostMs","finalArrivalMs","quietMs"];
  req(keys(app,[...flags,...counts,...times,"outcome","callbackError","events"])&&app.outcome==="pass"&&all(app,flags,true)&&app.callbackError===false,"callback identity and cleanup");
  req(eq(counts.map(k=>app[k]),[1,1,1,1,0,0]),"callback accounting");
  req(eq(times.map(k=>app[k]),[500,300,0,0,517,1035,319])&&0<=app.delayedPostMs&&app.delayedPostMs<=app.removedMs&&app.removedMs<app.delayedPostMs+app.delayMs&&app.quietMs>=app.quietTargetMs,"observed timing and retirement");
  const rows=app.events,expected=[["A",0,0],["B1",16666666,17],["control",516666646,517],["B2",1033333292,1035]];
  req(Array.isArray(rows)&&rows.length===4,"event inventory");
  for(let i=0;i<4;i++){
    const e=rows[i];
    req(keys(e,["label","frameDeltaNs","uptimeDeltaMs"])&&e.label===expected[i][0]&&e.frameDeltaNs===expected[i][1]&&e.uptimeDeltaMs===expected[i][2],"observed event order and deltas");
  }
  req(rows[0].uptimeDeltaMs<=app.delayedPostMs&&app.removedMs<=rows[1].uptimeDeltaMs&&rows[2].uptimeDeltaMs>=app.delayedPostMs+app.delayMs&&app.finalPostMs>=Math.max(rows[1].uptimeDeltaMs,rows[2].uptimeDeltaMs)&&rows[3].uptimeDeltaMs>=app.finalPostMs+app.delayMs&&app.finalArrivalMs>=rows[3].uptimeDeltaMs,"matched control and fresh chain");
  return {archivedRecordsChecked:1,run:r.run,actualCallbacks:4,removedOldCallbacksObserved:0,unexpectedCallbacks:0,matchedControlUptimeDeltaMs:517,freshB1UptimeDeltaMs:17,freshB2UptimeDeltaMs:1035,quietObservationMs:319,mainThreadOnly:true,sameChoreographer:true,explicitCleanupReturned:true,renderedFramesVerified:false,fpsVerified:false,nativeArm64RuntimeVerified:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkFrameArchiveNegatives(r){
  const cases=[
    ["archive identity",x=>x.job=0],["archive identity",x=>x.aggregate.sourceRevision="wrong"],["archive identity",x=>x.aggregate.run="0"],
    ...["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified","physicalPhonePairVerified","nativeArm64Verified","vulkanPresentationVerified","physicalDisplayVerified","screenshotsRetained","actualRenderedFramesVerified","fpsVerified","gameSchedulerTested","windowPresentationVerified","rawFrameTimestampsRetained"].map(k=>["scope",x=>x.aggregate[k]=true]),
    ...["syntheticApkBuilt","syntheticApkInstalled","frameCallbackRetirementVerified","delayedControlObserved","freshChainVerified","appResultObserved","probeCompleted"].map(k=>["result summary",x=>x.aggregate[k]=false]),
    ["result summary",x=>x.aggregate.instrumentationResultCode=0],["result summary",x=>x.aggregate.failureStage="callback"],
    ["runtime identity",x=>x.aggregate.runtimeDiagnostic.launcherElfMachine=183],["runtime identity",x=>x.aggregate.accelerationUsable=false],
    ["frame self-test",x=>x.oracleSelfTest.negativeControlsRejected=42],
    ...["oracleSelfTestPassed","matchedDelayedControlRequired","cancellationBeforeDueRequired","eitherControlB1OrderingAccepted","lateOldCallbackRejected","partialNotPromoted"].map(k=>["frame self-test",x=>x.oracleSelfTest[k]=false]),
    ["inventory self-test",x=>x.inventorySelfTest.missingOrAmbiguousDataRejected=false],
    ["SDK admission policy",x=>x.aggregate.publicSdkInventory.previousBundledInstallRepeated=true],
    ["existing SDK packages",x=>x.aggregate.publicSdkInventory.packages["platforms;android-35"].install={attempted:true}],
    ["system image admission",x=>x.aggregate.publicSdkInventory.finalInventory["system-images;android-35;google_apis;x86_64"].initialDataLayout="raw"],
    ["guest identity",x=>x.aggregate.guestIdentity.kernel="aarch64"],
    ...["identityVerified","mainThreadOnly","sameChoreographer","postedA","postedOld","postedControl","removedOld","postedB","postedFinal","cleanupReturned","reachedFinal"].map(k=>["callback identity and cleanup",x=>x.aggregate.application[k]=false]),
    ["callback identity and cleanup",x=>x.aggregate.application.callbackError=true],
    ["callback identity and cleanup",x=>x.aggregate.application.outcome="incomplete"],
    ...["aCount","bCount","controlCount","finalCount","oldCount","unexpected"].map(k=>["callback accounting",x=>x.aggregate.application[k]++]),
    ...["delayMs","quietTargetMs","delayedPostMs","removedMs","finalPostMs","finalArrivalMs","quietMs"].map(k=>["observed timing and retirement",x=>x.aggregate.application[k]++]),
    ["observed timing and retirement",x=>x.aggregate.application.removedMs=500],
    ["observed timing and retirement",x=>x.aggregate.application.quietMs=299],
    ["event inventory",x=>x.aggregate.application.events.pop()],
    ["event inventory",x=>x.aggregate.application.events.push({label:"old",frameDeltaNs:1100000000,uptimeDeltaMs:1100})],
    ["observed event order and deltas",x=>{const a=x.aggregate.application.events;[a[1],a[2]]=[a[2],a[1]]}],
    ["observed event order and deltas",x=>x.aggregate.application.events[2].label="old"]
  ];
  for(let i=0;i<4;i++){
    cases.push(["observed event order and deltas",x=>x.aggregate.application.events[i].frameDeltaNs++]);
    cases.push(["observed event order and deltas",x=>x.aggregate.application.events[i].uptimeDeltaMs++]);
    cases.push(["observed event order and deltas",x=>x.aggregate.application.events[i].rawTimestamp=0]);
  }
  let rejected=0;
  for(const [why,mutate] of cases){
    const copy=JSON.parse(JSON.stringify(r));mutate(copy);let err;
    try{verifyFrameArchive(copy)}catch(e){err=e}
    if(err?.message!=="FRAME: "+why)throw Error("FRAME mutation did not reject: "+why+" / "+err?.message);
    rejected++;
  }
  return rejected;
}

const frameRecord=JSON.parse(readFileSync(new URL("./evidence/47579854916.json",import.meta.url),"utf8"));
const frameArchive=verifyFrameArchive(frameRecord);
const frameNegatives=checkFrameArchiveNegatives(frameRecord);
// Batch 24: preserve actual capacity exception, release order and exact independent readback.
function verifyImageArchive(r){
  const req=(ok,why)=>{if(!ok)throw Error("IMAGE: "+why)};
  const a=r?.aggregate,t=r?.oracleSelfTest,s=r?.inventorySelfTest;
  const eq=(x,y)=>JSON.stringify(x)===JSON.stringify(y);
  const keys=(v,ks)=>v&&typeof v==="object"&&!Array.isArray(v)&&eq(Object.keys(v).sort(),[...ks].sort());
  const all=(v,ks,value)=>ks.every(k=>v?.[k]===value);
  const digests=["ee3d52489abb63885cc4d5e11162f3ed2d3242ed7ec07aaaafb3dc9f8730a42b","7914a64ae1e912a0f1f204f4721e651b5cbc7a865551e26a6ad79c07fb65070b","b94273cc16ad7b8bd0b71ddd5c167a0793c73d3af0b38d633d3e1525fb9bc054"];
  req(r?.run===47581620267&&r.job===145867127474&&r.sourceRevision==="8f2a29a565ad84187e95196940e9d084c2d5e5f3"&&a?.run===String(r.run)&&a.sourceRevision===r.sourceRevision&&a.schema===1&&a.evidenceKind==="owned_single_x86_64_app_image_queue_release","archive identity");
  req(all(a,["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified","physicalPhonePairVerified","nativeArm64Verified","vulkanPresentationVerified","physicalDisplayVerified","screenshotsRetained","producerStallMeasured","cameraTested","mediaCodecTested","rawPixelsRetained","windowPresentationVerified","gameRendererTested"],false),"scope");
  req(all(a,["syntheticApkBuilt","syntheticApkInstalled","imageQueueCapacityVerified","releaseRecoveryVerified","retainedImageUnchangedVerified","appResultObserved","probeCompleted"],true)&&a.instrumentationResultCode===-1&&a.failureStage===undefined&&a.outcome==="image_reader_limit_exception_release_and_fresh_readback_verified","result summary");
  req(a.emulatorVersion==="37.3.10"&&a.accelerationUsable===true&&a.emulatorProvisionExitCode===0&&a.runtimeDiagnostic?.sdkLauncherSelected===true&&a.runtimeDiagnostic?.launcherElfMachine===62&&a.runtimeDiagnostic?.sdkPackageVersion===a.emulatorVersion&&a.runtimeDiagnostic?.runtimeBannerVersion===a.emulatorVersion&&a.runtimeDiagnostic?.versionExitCode===0&&all(a.libpulseRepair,["attempted","installAttempted","verified"],true)&&a.runtimeDiagnostic?.libpulseCheck?.before?.status==="missing"&&a.runtimeDiagnostic?.libpulseCheck?.after?.status==="resolved","runtime identity");
  req(t?.negativeControlsRejected===47&&all(t,["oracleSelfTestPassed","capacityExceptionRequired","releaseBeforeThirdQueueRequired","retainedReadRequired","independentDigestsRequired","partialNotPromoted"],true)&&eq(t.expectedDigests,digests),"image self-test");
  req(all(s,["inventoryOraclePassed","noBundledRetry","incompletePackageRejected","missingPackageFailureStops","initialDataLayoutOraclePassed","missingOrAmbiguousDataRejected"],true)&&s.rawSdkOutputRetained===false,"inventory self-test");
  const platform="platforms;android-35",tools="build-tools;35.0.0",image="system-images;android-35;google_apis;x86_64",inv=a.publicSdkInventory,p=inv?.packages,fin=inv?.finalInventory;
  const empty=v=>Array.isArray(v)&&v.length===0;
  const present=(v,rev,jar,layout)=>v?.state==="present"&&v.metadataMatches===true&&eq(v.revision,rev)&&empty(v.missingRequiredFiles)&&empty(v.nonExecutableTools)&&v.platformJarReadable===jar&&v.initialDataLayout===layout;
  req(inv?.policy==="inventory_first_verified_initial_data_layout_no_retry"&&inv.previousBundledInstallRepeated===false&&inv.availableGiBAtStart===87&&inv.outcome==="existing_and_individually_verified_packages"&&a.publicSdkInstallExitCode===undefined&&keys(p,[platform,tools,image])&&keys(fin,[platform,tools,image]),"SDK admission policy");
  req(p[platform].install===null&&p[platform].after===null&&present(p[platform].before,[2,0,0],true,null)&&present(fin[platform],[2,0,0],true,null)&&p[tools].install===null&&p[tools].after===null&&present(p[tools].before,[35,0,0],null,null)&&present(fin[tools],[35,0,0],null,null),"existing SDK packages");
  const x=p[image];
  req(x.before?.state==="absent"&&x.before.metadataMatches===false&&x.before.revision===null&&x.before.initialDataLayout===null&&x.install?.attempted===true&&x.install.exitCode===0&&empty(x.install.categories)&&present(x.after,[9,0,0],null,"official_empty_data_marker")&&present(fin[image],[9,0,0],null,"official_empty_data_marker"),"system image admission");
  req(a.guestIdentity?.abi==="x86_64"&&a.guestIdentity.kernel==="x86_64"&&a.guestIdentity.api===35&&a.guestIdentity.bootRuntimeMatches===true,"guest identity");
  const app=a.application,flags=["identityVerified","configVerified","initialEmpty","limitRejected","retainedBUnchanged","recovered","finalEmpty","writerClosed","readerClosed"],counts=["queued","acquired","closed","limitExceptions"],config=["maxImages","width","height","format"];
  req(keys(app,[...flags,...counts,...config,"outcome","trace","reads"])&&app.outcome==="pass"&&all(app,flags,true),"image identity and cleanup");
  req(eq(config.map(k=>app[k]),[2,8,8,1]),"image configuration");
  req(eq(counts.map(k=>app[k]),[3,3,3,1]),"image accounting");
  const trace=["identity","config","initial_empty","queue_1","acquire_1","read_A","queue_2","acquire_2","read_B","limit_exception","close_A","queue_3","acquire_3","read_C","reread_B","close_B","close_C","final_empty","writer_closed","reader_closed"];
  req(eq(app.trace,trace),"observed acquisition and release order");
  const rows=app.reads,labels=["read_A","read_B","read_C","reread_B"],gens=[1,2,3,2];
  req(Array.isArray(rows)&&rows.length===4,"read inventory");
  for(let i=0;i<4;i++){
    const e=rows[i];
    req(keys(e,["label","generation","width","height","format","planes","pixelStride","rowStride","matches","otherPixels","sha256"])&&e.label===labels[i]&&e.generation===gens[i],"read identity");
    req(eq([e.width,e.height,e.format,e.planes,e.pixelStride,e.rowStride],[8,8,1,1,4,32]),"observed read layout");
    req(e.matches===64&&e.otherPixels===0&&e.sha256===digests[gens[i]-1],"exact pixel oracle");
  }
  req(rows[1].sha256===rows[3].sha256&&rows[1].rowStride===rows[3].rowStride,"retained image equality");
  return {archivedRecordsChecked:1,run:r.run,maxImages:2,actualCapacityExceptions:1,queuedImages:3,acquiredImages:3,closedImages:3,readObservations:4,exactPixelObservations:256,otherPixels:0,distinctGenerationDigests:3,retainedBUnchanged:true,initialAndFinalEmpty:true,explicitCleanupReturned:true,producerStallMeasured:false,windowPresentationVerified:false,nativeArm64RuntimeVerified:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkImageArchiveNegatives(r){
  const cases=[
    ["archive identity",x=>x.job=0],["archive identity",x=>x.aggregate.sourceRevision="wrong"],["archive identity",x=>x.aggregate.run="0"],
    ...["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified","physicalPhonePairVerified","nativeArm64Verified","vulkanPresentationVerified","physicalDisplayVerified","screenshotsRetained","producerStallMeasured","cameraTested","mediaCodecTested","rawPixelsRetained","windowPresentationVerified","gameRendererTested"].map(k=>["scope",x=>x.aggregate[k]=true]),
    ...["syntheticApkBuilt","syntheticApkInstalled","imageQueueCapacityVerified","releaseRecoveryVerified","retainedImageUnchangedVerified","appResultObserved","probeCompleted"].map(k=>["result summary",x=>x.aggregate[k]=false]),
    ["result summary",x=>x.aggregate.instrumentationResultCode=0],["result summary",x=>x.aggregate.failureStage="image_queue"],
    ["runtime identity",x=>x.aggregate.runtimeDiagnostic.launcherElfMachine=183],["runtime identity",x=>x.aggregate.accelerationUsable=false],
    ["image self-test",x=>x.oracleSelfTest.negativeControlsRejected=46],["image self-test",x=>x.oracleSelfTest.expectedDigests.reverse()],
    ...["oracleSelfTestPassed","capacityExceptionRequired","releaseBeforeThirdQueueRequired","retainedReadRequired","independentDigestsRequired","partialNotPromoted"].map(k=>["image self-test",x=>x.oracleSelfTest[k]=false]),
    ["inventory self-test",x=>x.inventorySelfTest.missingOrAmbiguousDataRejected=false],
    ["SDK admission policy",x=>x.aggregate.publicSdkInventory.previousBundledInstallRepeated=true],
    ["existing SDK packages",x=>x.aggregate.publicSdkInventory.packages["platforms;android-35"].install={attempted:true}],
    ["system image admission",x=>x.aggregate.publicSdkInventory.finalInventory["system-images;android-35;google_apis;x86_64"].initialDataLayout="raw"],
    ["guest identity",x=>x.aggregate.guestIdentity.kernel="aarch64"],
    ...["identityVerified","configVerified","initialEmpty","limitRejected","retainedBUnchanged","recovered","finalEmpty","writerClosed","readerClosed"].map(k=>["image identity and cleanup",x=>x.aggregate.application[k]=false]),
    ["image identity and cleanup",x=>x.aggregate.application.outcome="incomplete"],
    ...["maxImages","width","height","format"].map(k=>["image configuration",x=>x.aggregate.application[k]++]),
    ...["queued","acquired","closed","limitExceptions"].map(k=>["image accounting",x=>x.aggregate.application[k]--]),
    ...[2,9,10,11,12,14,17,18,19].map(i=>["observed acquisition and release order",x=>x.aggregate.application.trace.splice(i,1)]),
    ["observed acquisition and release order",x=>{const a=x.aggregate.application.trace;[a[10],a[11]]=[a[11],a[10]]}],
    ["read inventory",x=>x.aggregate.application.reads.pop()],
    ["read inventory",x=>x.aggregate.application.reads.push(x.aggregate.application.reads[3])],
    ["read identity",x=>x.aggregate.application.reads.reverse()]
  ];
  for(let i=0;i<4;i++){
    cases.push(["read identity",x=>x.aggregate.application.reads[i].generation++]);
    cases.push(["read identity",x=>x.aggregate.application.reads[i].label="wrong"]);
    cases.push(["read identity",x=>x.aggregate.application.reads[i].rawPixels=[]]);
    for(const k of ["width","height","format","planes","pixelStride","rowStride"])cases.push(["observed read layout",x=>x.aggregate.application.reads[i][k]++]);
    cases.push(["exact pixel oracle",x=>x.aggregate.application.reads[i].matches--]);
    cases.push(["exact pixel oracle",x=>x.aggregate.application.reads[i].otherPixels++]);
    cases.push(["exact pixel oracle",x=>x.aggregate.application.reads[i].sha256="0".repeat(64)]);
  }
  let rejected=0;
  for(const [why,mutate] of cases){
    const copy=JSON.parse(JSON.stringify(r));mutate(copy);let err;
    try{verifyImageArchive(copy)}catch(e){err=e}
    if(err?.message!=="IMAGE: "+why)throw Error("IMAGE mutation did not reject: "+why+" / "+err?.message);
    rejected++;
  }
  return rejected;
}

const imageRecord=JSON.parse(readFileSync(new URL("./evidence/47581620267.json",import.meta.url),"utf8"));
const imageArchive=verifyImageArchive(imageRecord);
const imageNegatives=checkImageArchiveNegatives(imageRecord);
// Batch 25: preserve actual short EOF rejection and fresh connection state.
function verifyStreamArchive(r){
  const req=(ok,why)=>{if(!ok)throw Error("STREAM: "+why)};
  const a=r?.aggregate,t=r?.oracleSelfTest,s=r?.inventorySelfTest;
  const eq=(x,y)=>JSON.stringify(x)===JSON.stringify(y);
  const keys=(v,ks)=>v&&typeof v==="object"&&!Array.isArray(v)&&eq(Object.keys(v).sort(),[...ks].sort());
  const all=(v,ks,value)=>ks.every(k=>v?.[k]===value);
  req(r?.run===47583437171&&r.job===145872905908&&r.sourceRevision==="38d474949aa1d7e934335dbcafda1347ea501754"&&a?.run===String(r.run)&&a.sourceRevision===r.sourceRevision&&a.schema===1&&a.evidenceKind==="owned_single_x86_64_app_loopback_tcp_stream","archive identity");
  req(all(a,["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified","physicalPhonePairVerified","nativeArm64Verified","vulkanPresentationVerified","physicalDisplayVerified","screenshotsRetained","wlanVerified","crossDeviceVerified","tlsVerified","gameProtocolTested","rawPayloadRetained","socketAddressesRetained","packetBoundariesMeasured"],false),"scope");
  req(all(a,["syntheticApkBuilt","syntheticApkInstalled","loopbackTcpFramingVerified","truncatedRequestRejected","freshConnectionVerified","appResultObserved","probeCompleted"],true)&&a.instrumentationResultCode===-1&&a.failureStage===undefined&&a.outcome==="loopback_tcp_short_eof_rejected_fresh_connection_verified","result summary");
  req(a.emulatorVersion==="37.3.10"&&a.accelerationUsable===true&&a.emulatorProvisionExitCode===0&&a.runtimeDiagnostic?.sdkLauncherSelected===true&&a.runtimeDiagnostic?.launcherElfMachine===62&&a.runtimeDiagnostic?.sdkPackageVersion===a.emulatorVersion&&a.runtimeDiagnostic?.runtimeBannerVersion===a.emulatorVersion&&a.runtimeDiagnostic?.versionExitCode===0&&all(a.libpulseRepair,["attempted","installAttempted","verified"],true)&&a.runtimeDiagnostic?.libpulseCheck?.before?.status==="missing"&&a.runtimeDiagnostic?.libpulseCheck?.after?.status==="resolved","runtime identity");
  req(t?.negativeControlsRejected===91&&all(t,["oracleSelfTestPassed","exactShortEofRequired","truncatedStateUnchangedRequired","freshConnectionRequired","independentDigestsRequired","loopbackAndHalfCloseRequired","partialNotPromoted"],true),"stream self-test");
  req(all(s,["inventoryOraclePassed","noBundledRetry","incompletePackageRejected","missingPackageFailureStops","initialDataLayoutOraclePassed","missingOrAmbiguousDataRejected"],true)&&s.rawSdkOutputRetained===false,"inventory self-test");
  const platform="platforms;android-35",tools="build-tools;35.0.0",image="system-images;android-35;google_apis;x86_64",inv=a.publicSdkInventory,p=inv?.packages,fin=inv?.finalInventory;
  const empty=v=>Array.isArray(v)&&v.length===0;
  const present=(v,rev,jar,layout)=>v?.state==="present"&&v.metadataMatches===true&&eq(v.revision,rev)&&empty(v.missingRequiredFiles)&&empty(v.nonExecutableTools)&&v.platformJarReadable===jar&&v.initialDataLayout===layout;
  req(inv?.policy==="inventory_first_verified_initial_data_layout_no_retry"&&inv.previousBundledInstallRepeated===false&&inv.availableGiBAtStart===83&&inv.outcome==="existing_and_individually_verified_packages"&&a.publicSdkInstallExitCode===undefined&&keys(p,[platform,tools,image])&&keys(fin,[platform,tools,image]),"SDK admission policy");
  req(p[platform].install===null&&p[platform].after===null&&present(p[platform].before,[2,0,0],true,null)&&present(fin[platform],[2,0,0],true,null)&&p[tools].install===null&&p[tools].after===null&&present(p[tools].before,[35,0,0],null,null)&&present(fin[tools],[35,0,0],null,null),"existing SDK packages");
  const x=p[image];
  req(x.before?.state==="absent"&&x.before.metadataMatches===false&&x.before.revision===null&&x.before.initialDataLayout===null&&x.install?.attempted===true&&x.install.exitCode===0&&empty(x.install.categories)&&present(x.after,[9,0,0],null,"official_empty_data_marker")&&present(fin[image],[9,0,0],null,"official_empty_data_marker"),"system image admission");
  req(a.guestIdentity?.abi==="x86_64"&&a.guestIdentity.kernel==="x86_64"&&a.guestIdentity.api===35&&a.guestIdentity.bootRuntimeMatches===true,"guest identity");
  const app=a.application,flags=["identityVerified","internetPermission","listenerLoopbackVerified","listenerClosed","workerTerminated"];
  req(keys(app,[...flags,"outcome","connections","finalGeneration","acceptedCount"])&&app.outcome==="pass"&&all(app,flags,true),"app identity and cleanup");
  req(app.finalGeneration===3&&app.acceptedCount===2,"final state");
  const rows=app.connections;
  req(Array.isArray(rows)&&rows.length===3,"connection inventory");
  const rf=["serverEndpointVerified","headerVerified","serverEof","requestPrefixVerified","serverOutputShutdown","serverClosed","clientEndpointVerified","clientOutputShutdown","clientEof","clientResponseVerified","clientClosed"];
  const states=["generation","beforeGeneration","beforeAccepted","afterGeneration","afterAccepted"];
  const counts=["serverReadBytes","serverResponseBytes","clientWriteBytes","clientWriteCalls","clientReadBytes"];
  const df=["serverRequestSha256","serverResponseSha256","clientRequestSha256","clientResponseSha256"];
  const expected=[
    {state:[1,0,0,1,1],count:[64,64,64,3,64],request:"deb8f6a0f96af0ded99a42c0e71bd8f7fb937069e3a2546a64700aeb98fb97d6",response:"1e7c907cbb86cbed2e647c0eeecddf8b4355e211b592952a3b67945d2865a32a"},
    {state:[2,1,1,1,1],count:[23,0,23,2,0],request:"a735672b22883d0216c9c786a62f0e874ac9a8c7116a5b7487cdb21decc79fc9",response:"e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"},
    {state:[3,1,1,3,2],count:[64,64,64,3,64],request:"af8b2ad377a16d61cda527bf9fe4ec2f2e171f8bb79d2c17929598958eecc446",response:"bb1d9bf2718d996cebaa332b9c322ea399f0f85e97f769075032cc5b999af61c"}
  ];
  for(let i=0;i<3;i++){
    const e=rows[i],v=expected[i];
    req(keys(e,[...rf,...states,...counts,...df,"accepted"])&&all(e,rf,true),"connection endpoint EOF and retirement");
    req(eq(states.map(k=>e[k]),v.state)&&e.accepted===(i!==1),"connection state transition");
    req(eq(counts.map(k=>e[k]),v.count),"connection byte accounting");
    req(eq(df.map(k=>e[k]),[v.request,v.response,v.request,v.response]),"payload digests");
  }
  return {archivedRecordsChecked:1,run:r.run,serialConnections:3,completeRequestsAccepted:2,truncatedRequestsRejected:1,requestPayloadBytes:151,responsePayloadBytes:128,truncatedRequestBytes:23,truncatedResponseBytes:0,rejectedStateUnchanged:true,finalGeneration:3,finalAcceptedCount:2,clientServerEofObservations:6,explicitSocketCloses:6,workerAndListenerRetired:true,crossDeviceVerified:false,wlanVerified:false,tlsVerified:false,nativeArm64RuntimeVerified:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkStreamArchiveNegatives(r){
  const cases=[
    ["archive identity",x=>x.job=0],["archive identity",x=>x.aggregate.sourceRevision="wrong"],["archive identity",x=>x.aggregate.run="0"],
    ...["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified","physicalPhonePairVerified","nativeArm64Verified","vulkanPresentationVerified","physicalDisplayVerified","screenshotsRetained","wlanVerified","crossDeviceVerified","tlsVerified","gameProtocolTested","rawPayloadRetained","socketAddressesRetained","packetBoundariesMeasured"].map(k=>["scope",x=>x.aggregate[k]=true]),
    ...["syntheticApkBuilt","syntheticApkInstalled","loopbackTcpFramingVerified","truncatedRequestRejected","freshConnectionVerified","appResultObserved","probeCompleted"].map(k=>["result summary",x=>x.aggregate[k]=false]),
    ["result summary",x=>x.aggregate.instrumentationResultCode=0],["result summary",x=>x.aggregate.failureStage="tcp_stream"],
    ["runtime identity",x=>x.aggregate.runtimeDiagnostic.launcherElfMachine=183],["runtime identity",x=>x.aggregate.accelerationUsable=false],
    ["stream self-test",x=>x.oracleSelfTest.negativeControlsRejected=90],
    ...["oracleSelfTestPassed","exactShortEofRequired","truncatedStateUnchangedRequired","freshConnectionRequired","independentDigestsRequired","loopbackAndHalfCloseRequired","partialNotPromoted"].map(k=>["stream self-test",x=>x.oracleSelfTest[k]=false]),
    ["inventory self-test",x=>x.inventorySelfTest.missingOrAmbiguousDataRejected=false],
    ["SDK admission policy",x=>x.aggregate.publicSdkInventory.previousBundledInstallRepeated=true],
    ["existing SDK packages",x=>x.aggregate.publicSdkInventory.packages["platforms;android-35"].install={attempted:true}],
    ["system image admission",x=>x.aggregate.publicSdkInventory.finalInventory["system-images;android-35;google_apis;x86_64"].initialDataLayout="raw"],
    ["guest identity",x=>x.aggregate.guestIdentity.kernel="aarch64"],
    ...["identityVerified","internetPermission","listenerLoopbackVerified","listenerClosed","workerTerminated"].map(k=>["app identity and cleanup",x=>x.aggregate.application[k]=false]),
    ["app identity and cleanup",x=>x.aggregate.application.outcome="incomplete"],
    ["final state",x=>x.aggregate.application.finalGeneration=2],["final state",x=>x.aggregate.application.acceptedCount=3],
    ["connection inventory",x=>x.aggregate.application.connections.pop()],["connection inventory",x=>x.aggregate.application.connections.push(x.aggregate.application.connections[2])],
    ["connection state transition",x=>x.aggregate.application.connections.reverse()]
  ];
  for(let i=0;i<3;i++){
    for(const k of ["serverEndpointVerified","headerVerified","serverEof","requestPrefixVerified","serverOutputShutdown","serverClosed","clientEndpointVerified","clientOutputShutdown","clientEof","clientResponseVerified","clientClosed"])cases.push(["connection endpoint EOF and retirement",x=>x.aggregate.application.connections[i][k]=false]);
    cases.push(["connection endpoint EOF and retirement",x=>x.aggregate.application.connections[i].rawPayload=[]]);
    for(const k of ["generation","beforeGeneration","beforeAccepted","afterGeneration","afterAccepted"])cases.push(["connection state transition",x=>x.aggregate.application.connections[i][k]++]);
    cases.push(["connection state transition",x=>x.aggregate.application.connections[i].accepted=!x.aggregate.application.connections[i].accepted]);
    for(const k of ["serverReadBytes","serverResponseBytes","clientWriteBytes","clientWriteCalls","clientReadBytes"])cases.push(["connection byte accounting",x=>x.aggregate.application.connections[i][k]++]);
    for(const k of ["serverRequestSha256","serverResponseSha256","clientRequestSha256","clientResponseSha256"])cases.push(["payload digests",x=>x.aggregate.application.connections[i][k]="0".repeat(64)]);
  }
  let rejected=0;
  for(const [why,mutate] of cases){
    const copy=JSON.parse(JSON.stringify(r));mutate(copy);let err;
    try{verifyStreamArchive(copy)}catch(e){err=e}
    if(err?.message!=="STREAM: "+why)throw Error("STREAM mutation did not reject: "+why+" / "+err?.message);
    rejected++;
  }
  return rejected;
}

const streamRecord=JSON.parse(readFileSync(new URL("./evidence/47583437171.json",import.meta.url),"utf8"));
const streamArchive=verifyStreamArchive(streamRecord);
const streamNegatives=checkStreamArchiveNegatives(streamRecord);
// Batch 26: preserve observed mapping protection, owner close and exact byte readback.
function verifyMemoryArchive(r){
  const req=(ok,why)=>{if(!ok)throw Error("MEMORY: "+why)};
  const a=r?.aggregate,t=r?.oracleSelfTest,s=r?.inventorySelfTest;
  const eq=(x,y)=>JSON.stringify(x)===JSON.stringify(y);
  const keys=(v,ks)=>v&&typeof v==="object"&&!Array.isArray(v)&&eq(Object.keys(v).sort(),[...ks].sort());
  const all=(v,ks,value)=>ks.every(k=>v?.[k]===value);
  const digests=["19359d1435e9e96e1e907318d82644c6055efd522404ca3b7ccc2f4e4af3ca0e","6c7af33ee067019e1f45c90fa4b3f01142a000971c3c3fc013b9ed4c75a64362","70503d39eaaacdceb03b437c18094f0524d7bedb9c7c567583ad3d87b831791a"];
  req(r?.run===47585120640&&r.job===145878239550&&r.sourceRevision==="3159bb137a08c9e4076edada0f5866af6b7b0be5"&&a?.run===String(r.run)&&a.sourceRevision===r.sourceRevision&&a.schema===1&&a.evidenceKind==="owned_single_x86_64_app_shared_memory_lifetime","archive identity");
  req(all(a,["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified","physicalPhonePairVerified","nativeArm64Verified","vulkanPresentationVerified","physicalDisplayVerified","screenshotsRetained","crossProcessSharingVerified","allocatorReclamationVerified","concurrentMemoryOrderingVerified","rawBytesRetained","gameMemoryTested"],false),"scope");
  req(all(a,["syntheticApkBuilt","syntheticApkInstalled","sharedMemoryProtectionVerified","existingMappingLifetimeVerified","afterOwnerCloseVerified","appResultObserved","probeCompleted"],true)&&a.instrumentationResultCode===-1&&a.failureStage===undefined&&a.outcome==="shared_memory_new_rw_denied_existing_maps_survive_owner_close_verified","result summary");
  req(a.emulatorVersion==="37.3.10"&&a.accelerationUsable===true&&a.emulatorProvisionExitCode===0&&a.runtimeDiagnostic?.sdkLauncherSelected===true&&a.runtimeDiagnostic?.launcherElfMachine===62&&a.runtimeDiagnostic?.sdkPackageVersion===a.emulatorVersion&&a.runtimeDiagnostic?.runtimeBannerVersion===a.emulatorVersion&&a.runtimeDiagnostic?.versionExitCode===0&&all(a.libpulseRepair,["attempted","installAttempted","verified"],true)&&a.runtimeDiagnostic?.libpulseCheck?.before?.status==="missing"&&a.runtimeDiagnostic?.libpulseCheck?.after?.status==="resolved","runtime identity");
  req(t?.negativeControlsRejected===90&&all(t,["oracleSelfTestPassed","newWritableMapDenialRequired","existingWritableMapStillUsableRequired","readOnlyWriteRejectionRequired","afterOwnerCloseReadWriteRequired","independentDigestsRequired","partialNotPromoted"],true)&&eq(t.expectedDigests,digests),"memory self-test");
  req(all(s,["inventoryOraclePassed","noBundledRetry","incompletePackageRejected","missingPackageFailureStops","initialDataLayoutOraclePassed","missingOrAmbiguousDataRejected"],true)&&s.rawSdkOutputRetained===false,"inventory self-test");
  const platform="platforms;android-35",tools="build-tools;35.0.0",image="system-images;android-35;google_apis;x86_64",inv=a.publicSdkInventory,p=inv?.packages,fin=inv?.finalInventory;
  const empty=v=>Array.isArray(v)&&v.length===0;
  const present=(v,rev,jar,layout)=>v?.state==="present"&&v.metadataMatches===true&&eq(v.revision,rev)&&empty(v.missingRequiredFiles)&&empty(v.nonExecutableTools)&&v.platformJarReadable===jar&&v.initialDataLayout===layout;
  req(inv?.policy==="inventory_first_verified_initial_data_layout_no_retry"&&inv.previousBundledInstallRepeated===false&&inv.availableGiBAtStart===83&&inv.outcome==="existing_and_individually_verified_packages"&&a.publicSdkInstallExitCode===undefined&&keys(p,[platform,tools,image])&&keys(fin,[platform,tools,image]),"SDK admission policy");
  req(p[platform].install===null&&p[platform].after===null&&present(p[platform].before,[2,0,0],true,null)&&present(fin[platform],[2,0,0],true,null)&&p[tools].install===null&&p[tools].after===null&&present(p[tools].before,[35,0,0],null,null)&&present(fin[tools],[35,0,0],null,null),"existing SDK packages");
  const x=p[image];
  req(x.before?.state==="absent"&&x.before.metadataMatches===false&&x.before.revision===null&&x.before.initialDataLayout===null&&x.install?.attempted===true&&x.install.exitCode===0&&empty(x.install.categories)&&present(x.after,[9,0,0],null,"official_empty_data_marker")&&present(fin[image],[9,0,0],null,"official_empty_data_marker"),"system image admission");
  req(a.guestIdentity?.abi==="x86_64"&&a.guestIdentity.kernel==="x86_64"&&a.guestIdentity.api===35&&a.guestIdentity.bootRuntimeMatches===true,"guest identity");
  const app=a.application,flags=["identityVerified","regionCreated","rwMapped","protectRead","newRwRejected","roMapped","roWriteRejected","ownerClosed","rwUnmapped","roUnmapped"];
  req(keys(app,[...flags,"outcome","mapError","size","writes","readCount","trace","reads"])&&app.outcome==="pass"&&all(app,flags,true),"mapping and cleanup");
  req(app.mapError==="EPERM","observed protection errno");
  req(app.size===4096&&app.writes===3&&app.readCount===7,"byte and operation accounting");
  const trace=["identity","create","map_rw","write_1","read_rw_1","protect_read","new_rw_rejected","map_ro","read_ro_1","ro_put_rejected","read_ro_1_unchanged","write_2","read_ro_2","close_owner","read_ro_after_close","write_3_after_close","read_rw_3","read_ro_3","unmap_ro","unmap_rw"];
  req(eq(app.trace,trace),"observed mapping lifetime order");
  const expected=[["read_rw_1",1,false],["read_ro_1",1,true],["read_ro_1_unchanged",1,true],["read_ro_2",2,true],["read_ro_after_close",2,true],["read_rw_3",3,false],["read_ro_3",3,true]];
  req(Array.isArray(app.reads)&&app.reads.length===7,"read inventory");
  for(let i=0;i<7;i++){
    const e=app.reads[i],[label,g,ro]=expected[i];
    req(keys(e,["label","generation","readOnly","direct","size","matches","otherBytes","sha256"])&&e.label===label&&e.generation===g&&e.readOnly===ro&&e.direct===true,"read mapping identity");
    req(e.size===4096&&e.matches===4096&&e.otherBytes===0&&e.sha256===digests[g-1],"exact byte oracle");
  }
  return {archivedRecordsChecked:1,run:r.run,ownedRegionBytes:4096,newWritableMapDenied:true,observedErrno:"EPERM",readOnlyPutRejected:true,existingMappingAfterOwnerCloseVerified:true,writeOperations:3,readObservations:7,exactByteObservations:28672,otherBytes:0,distinctGenerationDigests:3,explicitUnmaps:2,crossProcessSharingVerified:false,allocatorReclamationVerified:false,concurrentMemoryOrderingVerified:false,nativeArm64RuntimeVerified:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkMemoryArchiveNegatives(r){
  const cases=[
    ["archive identity",x=>x.job=0],["archive identity",x=>x.aggregate.sourceRevision="wrong"],["archive identity",x=>x.aggregate.run="0"],
    ...["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified","physicalPhonePairVerified","nativeArm64Verified","vulkanPresentationVerified","physicalDisplayVerified","screenshotsRetained","crossProcessSharingVerified","allocatorReclamationVerified","concurrentMemoryOrderingVerified","rawBytesRetained","gameMemoryTested"].map(k=>["scope",x=>x.aggregate[k]=true]),
    ...["syntheticApkBuilt","syntheticApkInstalled","sharedMemoryProtectionVerified","existingMappingLifetimeVerified","afterOwnerCloseVerified","appResultObserved","probeCompleted"].map(k=>["result summary",x=>x.aggregate[k]=false]),
    ["result summary",x=>x.aggregate.instrumentationResultCode=0],["result summary",x=>x.aggregate.failureStage="shared_memory"],
    ["runtime identity",x=>x.aggregate.runtimeDiagnostic.launcherElfMachine=183],["runtime identity",x=>x.aggregate.accelerationUsable=false],
    ["memory self-test",x=>x.oracleSelfTest.negativeControlsRejected=89],["memory self-test",x=>x.oracleSelfTest.expectedDigests.reverse()],
    ...["oracleSelfTestPassed","newWritableMapDenialRequired","existingWritableMapStillUsableRequired","readOnlyWriteRejectionRequired","afterOwnerCloseReadWriteRequired","independentDigestsRequired","partialNotPromoted"].map(k=>["memory self-test",x=>x.oracleSelfTest[k]=false]),
    ["inventory self-test",x=>x.inventorySelfTest.missingOrAmbiguousDataRejected=false],
    ["SDK admission policy",x=>x.aggregate.publicSdkInventory.previousBundledInstallRepeated=true],
    ["existing SDK packages",x=>x.aggregate.publicSdkInventory.packages["platforms;android-35"].install={attempted:true}],
    ["system image admission",x=>x.aggregate.publicSdkInventory.finalInventory["system-images;android-35;google_apis;x86_64"].initialDataLayout="raw"],
    ["guest identity",x=>x.aggregate.guestIdentity.kernel="aarch64"],
    ...["identityVerified","regionCreated","rwMapped","protectRead","newRwRejected","roMapped","roWriteRejected","ownerClosed","rwUnmapped","roUnmapped"].map(k=>["mapping and cleanup",x=>x.aggregate.application[k]=false]),
    ["mapping and cleanup",x=>x.aggregate.application.outcome="incomplete"],
    ...["none","EACCES","other"].map(v=>["observed protection errno",x=>x.aggregate.application.mapError=v]),
    ...["size","writes","readCount"].map(k=>["byte and operation accounting",x=>x.aggregate.application[k]--]),
    ...[2,5,6,7,9,10,11,13,14,15,18,19].map(i=>["observed mapping lifetime order",x=>x.aggregate.application.trace.splice(i,1)]),
    ["observed mapping lifetime order",x=>{const t=x.aggregate.application.trace;[t[13],t[14]]=[t[14],t[13]]}],
    ["read inventory",x=>x.aggregate.application.reads.pop()],
    ["read inventory",x=>x.aggregate.application.reads.push(x.aggregate.application.reads[6])],
    ["read mapping identity",x=>x.aggregate.application.reads.reverse()]
  ];
  for(let i=0;i<7;i++){
    cases.push(["read mapping identity",x=>x.aggregate.application.reads[i].generation++]);
    cases.push(["read mapping identity",x=>x.aggregate.application.reads[i].label="wrong"]);
    cases.push(["read mapping identity",x=>x.aggregate.application.reads[i].readOnly=!x.aggregate.application.reads[i].readOnly]);
    cases.push(["read mapping identity",x=>x.aggregate.application.reads[i].direct=false]);
    cases.push(["read mapping identity",x=>x.aggregate.application.reads[i].rawBytes=[]]);
    cases.push(["exact byte oracle",x=>x.aggregate.application.reads[i].size--]);
    cases.push(["exact byte oracle",x=>x.aggregate.application.reads[i].matches--]);
    cases.push(["exact byte oracle",x=>x.aggregate.application.reads[i].otherBytes++]);
    cases.push(["exact byte oracle",x=>x.aggregate.application.reads[i].sha256="0".repeat(64)]);
  }
  let rejected=0;
  for(const [why,mutate] of cases){
    const copy=JSON.parse(JSON.stringify(r));mutate(copy);let err;
    try{verifyMemoryArchive(copy)}catch(e){err=e}
    if(err?.message!=="MEMORY: "+why)throw Error("MEMORY mutation did not reject: "+why+" / "+err?.message);
    rejected++;
  }
  return rejected;
}

const memoryRecord=JSON.parse(readFileSync(new URL("./evidence/47585120640.json",import.meta.url),"utf8"));
const memoryArchive=verifyMemoryArchive(memoryRecord);
const memoryNegatives=checkMemoryArchiveNegatives(memoryRecord);
// Batch 27: preserve actual last-client destruction and fresh bound-only service state.
function verifyServiceRetireArchive(r){
  const req=(ok,why)=>{if(!ok)throw Error("SERVICE RETIRE: "+why)};
  const a=r?.aggregate,t=r?.oracleSelfTest,s=r?.inventorySelfTest;
  const eq=(x,y)=>JSON.stringify(x)===JSON.stringify(y);
  const keys=(v,ks)=>v&&typeof v==="object"&&!Array.isArray(v)&&eq(Object.keys(v).sort(),[...ks].sort());
  const all=(v,ks,value)=>ks.every(k=>v?.[k]===value);
  req(r?.run===47586913724&&r.job===145883979485&&r.sourceRevision==="39922f6f5359d8ab0fabe3f8ea2c604051760c15"&&a?.run===String(r.run)&&a.sourceRevision===r.sourceRevision&&a.schema===1&&a.evidenceKind==="owned_single_x86_64_app_bound_service_retirement","archive identity");
  req(all(a,["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified","physicalPhonePairVerified","nativeArm64Verified","vulkanPresentationVerified","physicalDisplayVerified","screenshotsRetained","crossProcessIpcVerified","binderDeathVerified","processExitVerified","forcedStopUsed","gameServiceTested"],false),"scope");
  req(all(a,["syntheticApkBuilt","syntheticApkInstalled","remainingClientVerified","lastClientDestroyVerified","freshServiceStateVerified","appResultObserved","probeCompleted"],true)&&a.instrumentationResultCode===-1&&a.failureStage===undefined&&a.outcome==="last_client_destroy_and_fresh_bound_service_state_verified","result summary");
  req(a.emulatorVersion==="37.3.10"&&a.accelerationUsable===true&&a.emulatorProvisionExitCode===0&&a.runtimeDiagnostic?.sdkLauncherSelected===true&&a.runtimeDiagnostic?.launcherElfMachine===62&&a.runtimeDiagnostic?.sdkPackageVersion===a.emulatorVersion&&a.runtimeDiagnostic?.runtimeBannerVersion===a.emulatorVersion&&a.runtimeDiagnostic?.versionExitCode===0&&all(a.libpulseRepair,["attempted","installAttempted","verified"],true)&&a.runtimeDiagnostic?.libpulseCheck?.before?.status==="missing"&&a.runtimeDiagnostic?.libpulseCheck?.after?.status==="resolved","runtime identity");
  req(t?.negativeControlsRejected===58&&all(t,["oracleSelfTestPassed","remainingClientRequired","actualDestroyBeforeFreshBindRequired","freshZeroStateRequired","secondDestroyRequired","partialNotPromoted"],true),"service self-test");
  req(all(s,["inventoryOraclePassed","noBundledRetry","incompletePackageRejected","missingPackageFailureStops","initialDataLayoutOraclePassed","missingOrAmbiguousDataRejected"],true)&&s.rawSdkOutputRetained===false,"inventory self-test");
  const platform="platforms;android-35",tools="build-tools;35.0.0",image="system-images;android-35;google_apis;x86_64",inv=a.publicSdkInventory,p=inv?.packages,fin=inv?.finalInventory;
  const empty=v=>Array.isArray(v)&&v.length===0;
  const present=(v,rev,jar,layout)=>v?.state==="present"&&v.metadataMatches===true&&eq(v.revision,rev)&&empty(v.missingRequiredFiles)&&empty(v.nonExecutableTools)&&v.platformJarReadable===jar&&v.initialDataLayout===layout;
  req(inv?.policy==="inventory_first_verified_initial_data_layout_no_retry"&&inv.previousBundledInstallRepeated===false&&inv.availableGiBAtStart===83&&inv.outcome==="existing_and_individually_verified_packages"&&a.publicSdkInstallExitCode===undefined&&keys(p,[platform,tools,image])&&keys(fin,[platform,tools,image]),"SDK admission policy");
  req(p[platform].install===null&&p[platform].after===null&&present(p[platform].before,[2,0,0],true,null)&&present(fin[platform],[2,0,0],true,null)&&p[tools].install===null&&p[tools].after===null&&present(p[tools].before,[35,0,0],null,null)&&present(fin[tools],[35,0,0],null,null),"existing SDK packages");
  const x=p[image];
  req(x.before?.state==="absent"&&x.before.metadataMatches===false&&x.before.revision===null&&x.before.initialDataLayout===null&&x.install?.attempted===true&&x.install.exitCode===0&&empty(x.install.categories)&&present(x.after,[9,0,0],null,"official_empty_data_marker")&&present(fin[image],[9,0,0],null,"official_empty_data_marker"),"system image admission");
  req(a.guestIdentity?.abi==="x86_64"&&a.guestIdentity.kernel==="x86_64"&&a.guestIdentity.api===35&&a.guestIdentity.bootRuntimeMatches===true,"guest identity");
  const app=a.application,flags=["identityVerified","mainOnly","sameInstance","retainedAfterA","firstDestroyObserved","freshInstance","freshZero","secondDestroyObserved"],counts=["connections","unbindReturns","creates","binds","unbinds","destroys","unexpected","active"],values=["afterAValue","secondValue","freshValue","thirdValue"];
  req(keys(app,[...flags,...counts,...values,"outcome","quietMs","trace"])&&app.outcome==="pass"&&all(app,flags,true),"service identity and lifecycle");
  req(eq(counts.map(k=>app[k]),[3,3,2,2,2,2,0,0]),"callback accounting");
  req(eq(values.map(k=>app[k]),[111,222,0,333]),"retained and fresh state");
  req(app.quietMs===301&&app.quietMs>=300,"observed remaining-client interval");
  const trace=["identity","bind_A","create_1","onbind_1","connected_A","A_write_111","bind_B","connected_B","B_read_111","unbind_A","B_after_A_111","B_write_222","unbind_B","onunbind_1","destroy_1","retired_1_observed","bind_C","create_2","onbind_2","connected_C","C_read_0","C_write_333","unbind_C","onunbind_2","destroy_2","retired_2_observed"];
  req(eq(app.trace,trace),"observed last-client lifecycle order");
  return {archivedRecordsChecked:1,run:r.run,actualConnections:3,explicitUnbindReturns:3,actualCreates:2,actualOnBindCallbacks:2,actualOnUnbindCallbacks:2,actualDestroys:2,observedEvents:26,unexpectedCallbacks:0,finalActiveInstances:0,remainingClientObservationMs:301,remainingClientValue:111,firstServiceFinalValue:222,freshServiceInitialValue:0,secondServiceFinalValue:333,actualDestroyBeforeFreshBindVerified:true,crossProcessIpcVerified:false,binderDeathVerified:false,processExitVerified:false,nativeArm64RuntimeVerified:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkServiceRetireArchiveNegatives(r){
  const cases=[
    ["archive identity",x=>x.job=0],["archive identity",x=>x.aggregate.sourceRevision="wrong"],["archive identity",x=>x.aggregate.run="0"],
    ...["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified","physicalPhonePairVerified","nativeArm64Verified","vulkanPresentationVerified","physicalDisplayVerified","screenshotsRetained","crossProcessIpcVerified","binderDeathVerified","processExitVerified","forcedStopUsed","gameServiceTested"].map(k=>["scope",x=>x.aggregate[k]=true]),
    ...["syntheticApkBuilt","syntheticApkInstalled","remainingClientVerified","lastClientDestroyVerified","freshServiceStateVerified","appResultObserved","probeCompleted"].map(k=>["result summary",x=>x.aggregate[k]=false]),
    ["result summary",x=>x.aggregate.instrumentationResultCode=0],["result summary",x=>x.aggregate.failureStage="service_retirement"],
    ["runtime identity",x=>x.aggregate.runtimeDiagnostic.launcherElfMachine=183],["runtime identity",x=>x.aggregate.accelerationUsable=false],
    ["service self-test",x=>x.oracleSelfTest.negativeControlsRejected=57],
    ...["oracleSelfTestPassed","remainingClientRequired","actualDestroyBeforeFreshBindRequired","freshZeroStateRequired","secondDestroyRequired","partialNotPromoted"].map(k=>["service self-test",x=>x.oracleSelfTest[k]=false]),
    ["inventory self-test",x=>x.inventorySelfTest.missingOrAmbiguousDataRejected=false],
    ["SDK admission policy",x=>x.aggregate.publicSdkInventory.previousBundledInstallRepeated=true],
    ["existing SDK packages",x=>x.aggregate.publicSdkInventory.packages["platforms;android-35"].install={attempted:true}],
    ["system image admission",x=>x.aggregate.publicSdkInventory.finalInventory["system-images;android-35;google_apis;x86_64"].initialDataLayout="raw"],
    ["guest identity",x=>x.aggregate.guestIdentity.kernel="aarch64"],
    ...["identityVerified","mainOnly","sameInstance","retainedAfterA","firstDestroyObserved","freshInstance","freshZero","secondDestroyObserved"].map(k=>["service identity and lifecycle",x=>x.aggregate.application[k]=false]),
    ["service identity and lifecycle",x=>x.aggregate.application.outcome="incomplete"],
    ["service identity and lifecycle",x=>x.aggregate.application.rawBinderToken="unexpected"],
    ...["connections","unbindReturns","creates","binds","unbinds","destroys","unexpected","active"].map(k=>["callback accounting",x=>x.aggregate.application[k]++]),
    ...["afterAValue","secondValue","freshValue","thirdValue"].map(k=>["retained and fresh state",x=>x.aggregate.application[k]++]),
    ["retained and fresh state",x=>x.aggregate.application.freshValue=222],
    ...[299,300,302].map(v=>["observed remaining-client interval",x=>x.aggregate.application.quietMs=v]),
    ...Array.from({length:26},(_,i)=>["observed last-client lifecycle order",x=>x.aggregate.application.trace.splice(i,1)]),
    ...[9,12,14,15,22,24].map(i=>["observed last-client lifecycle order",x=>{const t=x.aggregate.application.trace;[t[i],t[i+1]]=[t[i+1],t[i]]}]),
    ["observed last-client lifecycle order",x=>x.aggregate.application.trace.push("unexpected_death")],
    ["observed last-client lifecycle order",x=>x.aggregate.application.trace[14]="destroy_2"]
  ];
  let rejected=0;
  for(const [why,mutate] of cases){
    const copy=JSON.parse(JSON.stringify(r));mutate(copy);let err;
    try{verifyServiceRetireArchive(copy)}catch(e){err=e}
    if(err?.message!=="SERVICE RETIRE: "+why)throw Error("SERVICE RETIRE mutation did not reject: "+why+" / "+err?.message);
    rejected++;
  }
  return rejected;
}

const serviceRetireRecord=JSON.parse(readFileSync(new URL("./evidence/47586913724.json",import.meta.url),"utf8"));
const serviceRetireArchive=verifyServiceRetireArchive(serviceRetireRecord);
const serviceRetireNegatives=checkServiceRetireArchiveNegatives(serviceRetireRecord);
// Batch 28: preserve actual EGL window retirement, retained resources and separate display samples.
function verifyEglWindowArchive(r){
  const req=(ok,why)=>{if(!ok)throw Error("EGL WINDOW: "+why)};
  const a=r?.aggregate,t=r?.oracleSelfTest,s=r?.inventorySelfTest;
  const eq=(x,y)=>JSON.stringify(x)===JSON.stringify(y);
  const keys=(v,ks)=>v&&typeof v==="object"&&!Array.isArray(v)&&eq(Object.keys(v).sort(),[...ks].sort());
  const all=(v,ks,value)=>ks.every(k=>v?.[k]===value);
  req(r?.run===47589667786&&r.job===145892818400&&r.sourceRevision==="b4ae1aa023fcb88bdcb89c4e6fc43ca37f0c8129"&&a?.run===String(r.run)&&a.sourceRevision===r.sourceRevision&&a.schema===1&&a.evidenceKind==="owned_single_x86_64_app_egl_window_lifetime","archive identity");
  req(all(a,["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified","physicalPhonePairVerified","nativeArm64Verified","vulkanPresentationVerified","physicalDisplayVerified","screenshotsRetained","actualFirstPresentationTimeVerified","fpsVerified","physicalGpuVerified","gameRendererTested","rawPixelsRetained"],false),"scope");
  req(all(a,["syntheticApkBuilt","syntheticApkInstalled","eglWindowSwapVerified","composedDisplaySamplesVerified","retainedContextResourcesVerified","nativeWindowRetirementVerified","appResultObserved","probeCompleted"],true)&&a.instrumentationResultCode===-1&&a.failureStage===undefined&&a.outcome==="egl_window_swap_composed_samples_retained_context_verified","result summary");
  req(a.emulatorVersion==="37.3.10"&&a.accelerationUsable===true&&a.emulatorProvisionExitCode===0&&a.runtimeDiagnostic?.sdkLauncherSelected===true&&a.runtimeDiagnostic?.launcherElfMachine===62&&a.runtimeDiagnostic?.sdkPackageVersion===a.emulatorVersion&&a.runtimeDiagnostic?.runtimeBannerVersion===a.emulatorVersion&&a.runtimeDiagnostic?.versionExitCode===0&&all(a.libpulseRepair,["attempted","installAttempted","verified"],true)&&a.runtimeDiagnostic?.libpulseCheck?.before?.status==="missing"&&a.runtimeDiagnostic?.libpulseCheck?.after?.status==="resolved","runtime identity");
  req(t?.negativeControlsRejected===96&&all(t,["oracleSelfTestPassed","oneContextAndUploadRequired","bothGlAndDisplayRequired","oldSurfaceRetirementRequired","freshSurfaceRequired","partialNotPromoted"],true),"window self-test");
  req(all(s,["inventoryOraclePassed","noBundledRetry","incompletePackageRejected","missingPackageFailureStops","initialDataLayoutOraclePassed","missingOrAmbiguousDataRejected"],true)&&s.rawSdkOutputRetained===false,"inventory self-test");
  const platform="platforms;android-35",tools="build-tools;35.0.0",image="system-images;android-35;google_apis;x86_64",inv=a.publicSdkInventory,p=inv?.packages,fin=inv?.finalInventory;
  const empty=v=>Array.isArray(v)&&v.length===0;
  const present=(v,rev,jar,layout)=>v?.state==="present"&&v.metadataMatches===true&&eq(v.revision,rev)&&empty(v.missingRequiredFiles)&&empty(v.nonExecutableTools)&&v.platformJarReadable===jar&&v.initialDataLayout===layout;
  req(inv?.policy==="inventory_first_verified_initial_data_layout_no_retry"&&inv.previousBundledInstallRepeated===false&&inv.availableGiBAtStart===83&&inv.outcome==="existing_and_individually_verified_packages"&&a.publicSdkInstallExitCode===undefined&&keys(p,[platform,tools,image])&&keys(fin,[platform,tools,image]),"SDK admission policy");
  req(p[platform].install===null&&p[platform].after===null&&present(p[platform].before,[2,0,0],true,null)&&present(fin[platform],[2,0,0],true,null)&&p[tools].install===null&&p[tools].after===null&&present(p[tools].before,[35,0,0],null,null)&&present(fin[tools],[35,0,0],null,null),"existing SDK packages");
  const x=p[image];
  req(x.before?.state==="absent"&&x.before.metadataMatches===false&&x.before.revision===null&&x.before.initialDataLayout===null&&x.install?.attempted===true&&x.install.exitCode===0&&empty(x.install.categories)&&present(x.after,[9,0,0],null,"official_empty_data_marker")&&present(fin[image],[9,0,0],null,"official_empty_data_marker"),"system image admission");
  req(a.guestIdentity?.abi==="x86_64"&&a.guestIdentity.kernel==="x86_64"&&a.guestIdentity.api===35&&a.guestIdentity.bootRuntimeMatches===true,"guest identity");
  const app=a.application,flags=["identityVerified","mainOnly","configVerified","contextCreated","resourcesCreated","retainedResources","distinctViews","contextDestroyed","displayTerminated","threadReleased","finalNoCurrent"],counts=["contextCreations","uploads","programCreations","bufferCreations","unexpectedDestroys","activityCreations"];
  req(keys(app,[...flags,...counts,"outcome","clientVersion","eglError","glError","trace","phases"])&&app.outcome==="pass"&&all(app,flags,true),"window identity resources and cleanup");
  req(eq(counts.map(k=>app[k]),[1,1,1,1,0,1]),"resource accounting");
  req(app.clientVersion===3&&app.eglError===12288&&app.glError===0,"observed EGL and GL status");
  const trace=["identity","context_created","add_1","created_1","egl_surface_1","resources_created","readback_1","swap_1","unbind_1","display_1","egl_destroy_1","remove_1","destroyed_1","retired_1","add_2","created_2","egl_surface_2","resources_retained","readback_2","swap_2","unbind_2","display_2","egl_destroy_2","remove_2","destroyed_2","retired_2","context_destroyed","display_terminated","thread_released","no_current"];
  req(eq(app.trace,trace),"observed window retirement order");
  const pf=["currentVerified","swapReturned","noCurrentAfterSwap","displayVerified","eglSurfaceDestroyed"];
  const pc=["generation","width","height","glMatchPoints","glOtherPalettePoints","displaySamples","displayMatchPoints","displayOtherPalettePoints","created","destroyed","changed"];
  req(Array.isArray(app.phases)&&app.phases.length===2,"phase inventory");
  for(let i=0;i<2;i++){
    const p=app.phases[i];
    req(keys(p,[...pf,...pc])&&all(p,pf,true),"phase identity swap display and cleanup");
    req(p.generation===i+1&&p.width===912&&p.height===1752&&p.created===1&&p.destroyed===1&&p.changed===1,"observed surface geometry and callbacks");
    req(p.glMatchPoints===36&&p.glOtherPalettePoints===0&&p.displayMatchPoints===36&&p.displayOtherPalettePoints===0,"sample oracle");
    req(p.displaySamples===i+1,"observed display sampling attempts");
  }
  return {archivedRecordsChecked:1,run:r.run,contextCreations:1,programCreations:1,textureUploads:1,vertexBufferCreations:1,activityCreations:1,distinctWindowSurfaces:2,actualSwapReturns:2,eglSurfaceDestroyReturns:2,actualSurfaceDestroyedCallbacks:2,retainedContextResourcesVerified:true,glPointObservations:72,composedPointObservations:72,otherPalettePoints:0,displaySamplingAttempts:[1,2],observedEvents:30,unexpectedDestroys:0,finalNoCurrent:true,physicalGpuVerified:false,physicalDisplayVerified:false,actualFirstPresentationTimeVerified:false,fpsVerified:false,nativeArm64RuntimeVerified:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkEglWindowArchiveNegatives(r){
  const cases=[
    ["archive identity",x=>x.job=0],["archive identity",x=>x.aggregate.sourceRevision="wrong"],["archive identity",x=>x.aggregate.run="0"],
    ...["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified","physicalPhonePairVerified","nativeArm64Verified","vulkanPresentationVerified","physicalDisplayVerified","screenshotsRetained","actualFirstPresentationTimeVerified","fpsVerified","physicalGpuVerified","gameRendererTested","rawPixelsRetained"].map(k=>["scope",x=>x.aggregate[k]=true]),
    ...["syntheticApkBuilt","syntheticApkInstalled","eglWindowSwapVerified","composedDisplaySamplesVerified","retainedContextResourcesVerified","nativeWindowRetirementVerified","appResultObserved","probeCompleted"].map(k=>["result summary",x=>x.aggregate[k]=false]),
    ["result summary",x=>x.aggregate.instrumentationResultCode=0],["result summary",x=>x.aggregate.failureStage="egl_window"],
    ["runtime identity",x=>x.aggregate.runtimeDiagnostic.launcherElfMachine=183],["runtime identity",x=>x.aggregate.accelerationUsable=false],
    ["window self-test",x=>x.oracleSelfTest.negativeControlsRejected=95],
    ...["oracleSelfTestPassed","oneContextAndUploadRequired","bothGlAndDisplayRequired","oldSurfaceRetirementRequired","freshSurfaceRequired","partialNotPromoted"].map(k=>["window self-test",x=>x.oracleSelfTest[k]=false]),
    ["inventory self-test",x=>x.inventorySelfTest.missingOrAmbiguousDataRejected=false],
    ["SDK admission policy",x=>x.aggregate.publicSdkInventory.previousBundledInstallRepeated=true],
    ["existing SDK packages",x=>x.aggregate.publicSdkInventory.packages["platforms;android-35"].install={attempted:true}],
    ["system image admission",x=>x.aggregate.publicSdkInventory.finalInventory["system-images;android-35;google_apis;x86_64"].initialDataLayout="raw"],
    ["guest identity",x=>x.aggregate.guestIdentity.kernel="aarch64"],
    ...["identityVerified","mainOnly","configVerified","contextCreated","resourcesCreated","retainedResources","distinctViews","contextDestroyed","displayTerminated","threadReleased","finalNoCurrent"].map(k=>["window identity resources and cleanup",x=>x.aggregate.application[k]=false]),
    ["window identity resources and cleanup",x=>x.aggregate.application.outcome="incomplete"],
    ["window identity resources and cleanup",x=>x.aggregate.application.rawHandles=[1,2]],
    ...["contextCreations","uploads","programCreations","bufferCreations","unexpectedDestroys","activityCreations"].map(k=>["resource accounting",x=>x.aggregate.application[k]++]),
    ["observed EGL and GL status",x=>x.aggregate.application.clientVersion=2],
    ["observed EGL and GL status",x=>x.aggregate.application.eglError=12289],
    ["observed EGL and GL status",x=>x.aggregate.application.glError=1280],
    ...Array.from({length:30},(_,i)=>["observed window retirement order",x=>x.aggregate.application.trace.splice(i,1)]),
    ...[8,10,12,13,16,17,22,24,26].map(i=>["observed window retirement order",x=>{const t=x.aggregate.application.trace;[t[i],t[i+1]]=[t[i+1],t[i]]}]),
    ["observed window retirement order",x=>x.aggregate.application.trace.splice(18,0,"resources_created")],
    ["phase inventory",x=>x.aggregate.application.phases.pop()],
    ["phase inventory",x=>x.aggregate.application.phases.push(x.aggregate.application.phases[1])],
    ["observed surface geometry and callbacks",x=>x.aggregate.application.phases.reverse()]
  ];
  for(let i=0;i<2;i++){
    for(const k of ["currentVerified","swapReturned","noCurrentAfterSwap","displayVerified","eglSurfaceDestroyed"])cases.push(["phase identity swap display and cleanup",x=>x.aggregate.application.phases[i][k]=false]);
    cases.push(["phase identity swap display and cleanup",x=>x.aggregate.application.phases[i].rawPixels=[]]);
    for(const k of ["generation","width","height","created","destroyed","changed"])cases.push(["observed surface geometry and callbacks",x=>x.aggregate.application.phases[i][k]++]);
    for(const k of ["glMatchPoints","glOtherPalettePoints","displayMatchPoints","displayOtherPalettePoints"])cases.push(["sample oracle",x=>x.aggregate.application.phases[i][k]++]);
    cases.push(["observed display sampling attempts",x=>x.aggregate.application.phases[i].displaySamples++]);
  }
  let rejected=0;
  for(const [why,mutate] of cases){
    const copy=JSON.parse(JSON.stringify(r));mutate(copy);let err;
    try{verifyEglWindowArchive(copy)}catch(e){err=e}
    if(err?.message!=="EGL WINDOW: "+why)throw Error("EGL WINDOW mutation did not reject: "+why+" / "+err?.message);
    rejected++;
  }
  return rejected;
}

const eglWindowRecord=JSON.parse(readFileSync(new URL("./evidence/47589667786.json",import.meta.url),"utf8"));
const eglWindowArchive=verifyEglWindowArchive(eglWindowRecord);
const eglWindowNegatives=checkEglWindowArchiveNegatives(eglWindowRecord);
// Batch 29: preserve signed synthetic asset inventory, bounded EOF and independent read windows.
function verifyAssetStreamArchive(r){
  const req=(ok,why)=>{if(!ok)throw Error("ASSET STREAM: "+why)};
  const a=r?.aggregate,t=r?.oracleSelfTest,s=r?.inventorySelfTest;
  const eq=(x,y)=>JSON.stringify(x)===JSON.stringify(y);
  const keys=(v,ks)=>v&&typeof v==="object"&&!Array.isArray(v)&&eq(Object.keys(v).sort(),[...ks].sort());
  const all=(v,ks,value)=>ks.every(k=>v?.[k]===value);
  const hashes=["da49c6e3743a2fc4090d3bb968fd59cae3ec739768e6bfa4100af87b7d628cbf","614da5a8efc534bef23872378fbfd7b4cd3affd8a16aa69bcabaebc38fca6b1e","609de607d7e7dd170e3156e67b2e19977bd8a0d8fa903d9a4613735db66209a8","1c50ce3886c4092592f70de4ccb6936f4cd91309370078ad4e2170bc27f73dfe","ed73654bea838e7cc5fbcbfcd8319a265321f79fea33f3a6ff9d392452f08757"];
  req(r?.run===47592395909&&r.job===145901533236&&r.sourceRevision==="6162fcf3b0f12153a2e2fccfe0eb894c89245229"&&a?.run===String(r.run)&&a.sourceRevision===r.sourceRevision&&a.schema===1&&a.evidenceKind==="owned_single_x86_64_app_asset_stream","archive identity");
  req(all(a,["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified","physicalPhonePairVerified","nativeArm64Verified","vulkanPresentationVerified","physicalDisplayVerified","screenshotsRetained","nativeAssetManagerVerified","assetPerformanceVerified","rawAssetBytesRetained","gameAssetsTested"],false),"scope");
  req(all(a,["syntheticApkBuilt","syntheticApkInstalled","signedAssetInventoryVerified","assetStreamingVerified","boundedDescriptorVerified","independentDescriptorPositionsVerified","appResultObserved","probeCompleted"],true)&&a.instrumentationResultCode===-1&&a.failureStage===undefined&&a.outcome==="apk_asset_stream_compression_and_bounded_descriptor_verified","result summary");
  req(a.emulatorVersion==="37.3.10"&&a.accelerationUsable===true&&a.emulatorProvisionExitCode===0&&a.runtimeDiagnostic?.sdkLauncherSelected===true&&a.runtimeDiagnostic?.launcherElfMachine===62&&a.runtimeDiagnostic?.sdkPackageVersion===a.emulatorVersion&&a.runtimeDiagnostic?.runtimeBannerVersion===a.emulatorVersion&&a.runtimeDiagnostic?.versionExitCode===0&&all(a.libpulseRepair,["attempted","installAttempted","verified"],true)&&a.runtimeDiagnostic?.libpulseCheck?.before?.status==="missing"&&a.runtimeDiagnostic?.libpulseCheck?.after?.status==="resolved","runtime identity");
  req(t?.negativeControlsRejected===81&&all(t,["oracleSelfTestPassed","signedPackageAssetInventoryRequired","compressedFdRejectionRequired","boundedTailEofRequired","independentPositionsRequired","independentDigestsRequired","partialNotPromoted"],true),"asset self-test");
  req(all(s,["inventoryOraclePassed","noBundledRetry","incompletePackageRejected","missingPackageFailureStops","initialDataLayoutOraclePassed","missingOrAmbiguousDataRejected"],true)&&s.rawSdkOutputRetained===false,"inventory self-test");
  const platform="platforms;android-35",tools="build-tools;35.0.0",image="system-images;android-35;google_apis;x86_64",inv=a.publicSdkInventory,p=inv?.packages,fin=inv?.finalInventory;
  const empty=v=>Array.isArray(v)&&v.length===0;
  const present=(v,rev,jar,layout)=>v?.state==="present"&&v.metadataMatches===true&&eq(v.revision,rev)&&empty(v.missingRequiredFiles)&&empty(v.nonExecutableTools)&&v.platformJarReadable===jar&&v.initialDataLayout===layout;
  req(inv?.policy==="inventory_first_verified_initial_data_layout_no_retry"&&inv.previousBundledInstallRepeated===false&&inv.availableGiBAtStart===83&&inv.outcome==="existing_and_individually_verified_packages"&&a.publicSdkInstallExitCode===undefined&&keys(p,[platform,tools,image])&&keys(fin,[platform,tools,image]),"SDK admission policy");
  req(p[platform].install===null&&p[platform].after===null&&present(p[platform].before,[2,0,0],true,null)&&present(fin[platform],[2,0,0],true,null)&&p[tools].install===null&&p[tools].after===null&&present(p[tools].before,[35,0,0],null,null)&&present(fin[tools],[35,0,0],null,null),"existing SDK packages");
  const x=p[image];
  req(x.before?.state==="absent"&&x.before.metadataMatches===false&&x.before.revision===null&&x.before.initialDataLayout===null&&x.install?.attempted===true&&x.install.exitCode===0&&empty(x.install.categories)&&present(x.after,[9,0,0],null,"official_empty_data_marker")&&present(fin[image],[9,0,0],null,"official_empty_data_marker"),"system image admission");
  req(a.guestIdentity?.abi==="x86_64"&&a.guestIdentity.kernel==="x86_64"&&a.guestIdentity.api===35&&a.guestIdentity.bootRuntimeMatches===true,"guest identity");
  const inventory=a.signedAssetInventory;
  req(Array.isArray(inventory)&&inventory.length===2,"signed asset inventory count");
  for(let i=0;i<2;i++){
    const v=inventory[i];
    req(keys(v,["generation","method","size","sha256"])&&v.generation===i+1&&v.method===[0,8][i]&&v.size===4096&&v.sha256===hashes[i],"signed asset inventory entry");
  }
  const app=a.application,flags=["identityVerified","compressedFdRejected","descriptorVerified","fullEof","tailEof","tailBounded","independentStreams"];
  req(keys(app,[...flags,"outcome","compressedError","closes","fdOpens","trace","reads"])&&app.outcome==="pass"&&all(app,flags,true),"asset identity EOF and cleanup");
  req(app.compressedError==="FileNotFoundException","observed compressed descriptor rejection");
  req(app.closes===5&&app.fdOpens===3,"descriptor accounting");
  const trace=["identity","stored_stream","stored_stream_eof","stored_stream_closed","deflated_stream","deflated_stream_eof","deflated_stream_closed","compressed_fd_rejected","stored_fd_open","stored_fd_full","stored_fd_eof","stored_fd_closed","two_fd_open","independent_skips","tail","tail_eof","middle","middle_next","independent_positions_verified","two_fd_closed"];
  req(eq(app.trace,trace),"observed asset read order");
  const reads=[["stored_stream",1,0,4096,0],["deflated_stream",2,0,4096,1],["stored_fd_full",1,0,4096,0],["tail",1,3584,512,2],["middle",1,137,257,3],["middle_next",1,394,257,4]];
  req(Array.isArray(app.reads)&&app.reads.length===6,"read inventory");
  for(let i=0;i<6;i++){
    const row=app.reads[i],[label,g,o,len,h]=reads[i];
    req(keys(row,["label","generation","offset","length","matches","otherBytes","sha256"])&&row.label===label&&row.generation===g&&row.offset===o&&row.length===len&&row.offset+row.length<=4096,"observed read window");
    req(row.matches===len&&row.otherBytes===0&&row.sha256===hashes[h],"exact asset digest and bytes");
  }
  return {archivedRecordsChecked:1,run:r.run,signedAssetEntries:2,storedZipMethod:0,deflatedZipMethod:8,assetBytes:8192,readObservations:6,exactByteObservations:13314,otherBytes:0,distinctDigests:5,observedCompressedFdRejection:"FileNotFoundException",storedDescriptorOpens:3,streamCloses:5,tailOffset:3584,tailBytes:512,independentWindowOffsets:[137,394],independentWindowLengths:[257,257],observedEvents:20,nativeAssetManagerVerified:false,assetPerformanceVerified:false,gameAssetsTested:false,nativeArm64RuntimeVerified:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkAssetStreamArchiveNegatives(r){
  const cases=[
    ["archive identity",x=>x.job=0],["archive identity",x=>x.aggregate.sourceRevision="wrong"],["archive identity",x=>x.aggregate.run="0"],
    ...["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified","physicalPhonePairVerified","nativeArm64Verified","vulkanPresentationVerified","physicalDisplayVerified","screenshotsRetained","nativeAssetManagerVerified","assetPerformanceVerified","rawAssetBytesRetained","gameAssetsTested"].map(k=>["scope",x=>x.aggregate[k]=true]),
    ...["syntheticApkBuilt","syntheticApkInstalled","signedAssetInventoryVerified","assetStreamingVerified","boundedDescriptorVerified","independentDescriptorPositionsVerified","appResultObserved","probeCompleted"].map(k=>["result summary",x=>x.aggregate[k]=false]),
    ["result summary",x=>x.aggregate.instrumentationResultCode=0],["result summary",x=>x.aggregate.failureStage="asset_stream"],
    ["runtime identity",x=>x.aggregate.runtimeDiagnostic.launcherElfMachine=183],["runtime identity",x=>x.aggregate.accelerationUsable=false],
    ["asset self-test",x=>x.oracleSelfTest.negativeControlsRejected=80],
    ...["oracleSelfTestPassed","signedPackageAssetInventoryRequired","compressedFdRejectionRequired","boundedTailEofRequired","independentPositionsRequired","independentDigestsRequired","partialNotPromoted"].map(k=>["asset self-test",x=>x.oracleSelfTest[k]=false]),
    ["inventory self-test",x=>x.inventorySelfTest.missingOrAmbiguousDataRejected=false],
    ["SDK admission policy",x=>x.aggregate.publicSdkInventory.previousBundledInstallRepeated=true],
    ["existing SDK packages",x=>x.aggregate.publicSdkInventory.packages["platforms;android-35"].install={attempted:true}],
    ["system image admission",x=>x.aggregate.publicSdkInventory.finalInventory["system-images;android-35;google_apis;x86_64"].initialDataLayout="raw"],
    ["guest identity",x=>x.aggregate.guestIdentity.kernel="aarch64"],
    ["signed asset inventory count",x=>x.aggregate.signedAssetInventory.pop()],
    ["signed asset inventory entry",x=>x.aggregate.signedAssetInventory.reverse()],
    ...["identityVerified","compressedFdRejected","descriptorVerified","fullEof","tailEof","tailBounded","independentStreams"].map(k=>["asset identity EOF and cleanup",x=>x.aggregate.application[k]=false]),
    ["asset identity EOF and cleanup",x=>x.aggregate.application.outcome="incomplete"],
    ["asset identity EOF and cleanup",x=>x.aggregate.application.rawBytes=[]],
    ...["none","IOException","close failure"].map(v=>["observed compressed descriptor rejection",x=>x.aggregate.application.compressedError=v]),
    ["descriptor accounting",x=>x.aggregate.application.closes--],["descriptor accounting",x=>x.aggregate.application.fdOpens--],
    ...Array.from({length:20},(_,i)=>["observed asset read order",x=>x.aggregate.application.trace.splice(i,1)]),
    ...[2,5,7,10,13,15,17,18].map(i=>["observed asset read order",x=>{const t=x.aggregate.application.trace;[t[i],t[i+1]]=[t[i+1],t[i]]}]),
    ["read inventory",x=>x.aggregate.application.reads.pop()],["read inventory",x=>x.aggregate.application.reads.push(x.aggregate.application.reads[0])],
    ["observed read window",x=>x.aggregate.application.reads.reverse()]
  ];
  for(let i=0;i<2;i++){
    for(const k of ["generation","method","size"])cases.push(["signed asset inventory entry",x=>x.aggregate.signedAssetInventory[i][k]++]);
    cases.push(["signed asset inventory entry",x=>x.aggregate.signedAssetInventory[i].sha256="0".repeat(64)]);
    cases.push(["signed asset inventory entry",x=>x.aggregate.signedAssetInventory[i].rawBytes=[]]);
  }
  for(let i=0;i<6;i++){
    for(const k of ["generation","offset","length"])cases.push(["observed read window",x=>x.aggregate.application.reads[i][k]++]);
    cases.push(["observed read window",x=>x.aggregate.application.reads[i].label="wrong"]);
    cases.push(["observed read window",x=>x.aggregate.application.reads[i].rawBytes=[]]);
    for(const k of ["matches","otherBytes"])cases.push(["exact asset digest and bytes",x=>x.aggregate.application.reads[i][k]++]);
    cases.push(["exact asset digest and bytes",x=>x.aggregate.application.reads[i].sha256="0".repeat(64)]);
  }
  let rejected=0;
  for(const [why,mutate] of cases){
    const copy=JSON.parse(JSON.stringify(r));mutate(copy);let err;
    try{verifyAssetStreamArchive(copy)}catch(e){err=e}
    if(err?.message!=="ASSET STREAM: "+why)throw Error("ASSET STREAM mutation did not reject: "+why+" / "+err?.message);
    rejected++;
  }
  return rejected;
}

const assetStreamRecord=JSON.parse(readFileSync(new URL("./evidence/47592395909.json",import.meta.url),"utf8"));
const assetStreamArchive=verifyAssetStreamArchive(assetStreamRecord);
const assetStreamNegatives=checkAssetStreamArchiveNegatives(assetStreamRecord);
// Batch 30: preserve signed native package identity and actual serial worker JNI lifetime.
function verifyJniThreadsArchive(r){
  const req=(ok,why)=>{if(!ok)throw Error("JNI THREADS: "+why)};
  const a=r?.aggregate,t=r?.oracleSelfTest,s=r?.inventorySelfTest;
  const eq=(x,y)=>JSON.stringify(x)===JSON.stringify(y);
  const keys=(v,ks)=>v&&typeof v==="object"&&!Array.isArray(v)&&eq(Object.keys(v).sort(),[...ks].sort());
  const all=(v,ks,value)=>ks.every(k=>v?.[k]===value);
  req(r?.run===47594048141&&r.job===145906801620&&r.sourceRevision==="f9f3c1540081293364f447b92a954fa88f78886e"&&a?.run===String(r.run)&&a.sourceRevision===r.sourceRevision&&a.schema===1&&a.evidenceKind==="owned_single_x86_64_app_jni_threads","archive identity");
  req(all(a,["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified","physicalPhonePairVerified","nativeArm64Verified","vulkanPresentationVerified","physicalDisplayVerified","screenshotsRetained","nativeThreadPoolVerified","concurrentWorkersVerified","globalReferenceGcVerified","gameNativeThreadsTested","rawThreadIdsRetained"],false),"scope");
  req(all(a,["syntheticApkBuilt","syntheticApkInstalled","jniWorkerAttachmentVerified","jniCallbackIdentityVerified","jniWorkerRetirementVerified","appResultObserved","probeCompleted"],true)&&a.instrumentationResultCode===-1&&a.failureStage===undefined&&a.outcome==="jni_native_thread_attach_callback_detach_join_verified","result summary");
  req(a.emulatorVersion==="37.3.10"&&a.accelerationUsable===true&&a.emulatorProvisionExitCode===0&&a.runtimeDiagnostic?.sdkLauncherSelected===true&&a.runtimeDiagnostic?.launcherElfMachine===62&&a.runtimeDiagnostic?.sdkPackageVersion===a.emulatorVersion&&a.runtimeDiagnostic?.runtimeBannerVersion===a.emulatorVersion&&a.runtimeDiagnostic?.versionExitCode===0&&all(a.libpulseRepair,["attempted","installAttempted","verified"],true)&&a.runtimeDiagnostic?.libpulseCheck?.before?.status==="missing"&&a.runtimeDiagnostic?.libpulseCheck?.after?.status==="resolved","runtime identity");
  req(t?.negativeControlsRejected===87&&all(t,["oracleSelfTestPassed","detachedBeforeAndAfterRequired","workerThreadIdentityRequired","callbackReturnValuesRequired","joinBeforeNextGenerationRequired","globalReferenceReleaseRequired","partialNotPromoted"],true),"JNI self-test");
  req(all(s,["inventoryOraclePassed","noBundledRetry","incompletePackageRejected","missingPackageFailureStops","initialDataLayoutOraclePassed","missingOrAmbiguousDataRejected"],true)&&s.rawSdkOutputRetained===false,"inventory self-test");
  const platform="platforms;android-35",tools="build-tools;35.0.0",image="system-images;android-35;google_apis;x86_64",inv=a.publicSdkInventory,p=inv?.packages,fin=inv?.finalInventory;
  const empty=v=>Array.isArray(v)&&v.length===0;
  const present=(v,rev,jar,layout)=>v?.state==="present"&&v.metadataMatches===true&&eq(v.revision,rev)&&empty(v.missingRequiredFiles)&&empty(v.nonExecutableTools)&&v.platformJarReadable===jar&&v.initialDataLayout===layout;
  req(inv?.policy==="inventory_first_verified_initial_data_layout_no_retry"&&inv.previousBundledInstallRepeated===false&&inv.availableGiBAtStart===87&&inv.outcome==="existing_and_individually_verified_packages"&&a.publicSdkInstallExitCode===undefined&&keys(p,[platform,tools,image])&&keys(fin,[platform,tools,image]),"SDK admission policy");
  req(p[platform].install===null&&p[platform].after===null&&present(p[platform].before,[2,0,0],true,null)&&present(fin[platform],[2,0,0],true,null)&&p[tools].install===null&&p[tools].after===null&&present(p[tools].before,[35,0,0],null,null)&&present(fin[tools],[35,0,0],null,null),"existing SDK packages");
  const x=p[image];
  req(x.before?.state==="absent"&&x.before.metadataMatches===false&&x.before.revision===null&&x.before.initialDataLayout===null&&x.install?.attempted===true&&x.install.exitCode===0&&empty(x.install.categories)&&present(x.after,[9,0,0],null,"official_empty_data_marker")&&present(fin[image],[9,0,0],null,"official_empty_data_marker"),"system image admission");
  const ndk=a.ndkInventory;
  req(keys(ndk,["before","install","after"])&&ndk.before?.state==="absent"&&ndk.before.revisionMatches===false&&ndk.before.compilerExecutable===false&&ndk.install?.attempted===true&&ndk.install.exitCode===0&&empty(ndk.install.categories)&&ndk.after?.state==="present"&&ndk.after.revisionMatches===true&&ndk.after.compilerExecutable===true,"observed NDK admission");
  const id=a.packageIdentity;
  req(keys(id,["elfMachine","elfClassBits","elfType","nativeLibraryEntries","librarySha256","apkSha256"])&&id.elfMachine===62&&id.elfClassBits===64&&id.elfType===3&&id.nativeLibraryEntries===1&&id.librarySha256==="e67994430f5ad740866345e70aab2f89384a9086f6b735f71fd7868e1618381c"&&id.apkSha256==="f76d6ca1770a876bdebea069128e86d2b2534d7f3cfe3ef5004f815964ae2aab","observed signed package identity");
  req(a.guestIdentity?.abi==="x86_64"&&a.guestIdentity.kernel==="x86_64"&&a.guestIdentity.api===35&&a.guestIdentity.bootRuntimeMatches===true,"guest identity");
  const app=a.application,flags=["identityVerified","libraryLoaded","distinctWorkers","callerRetained"];
  req(keys(app,[...flags,"outcome","unexpected","activeGeneration","trace","workers","callbacks"])&&app.outcome==="pass"&&all(app,flags,true)&&app.unexpected===0&&app.activeGeneration===0,"caller and worker lifecycle summary");
  const trace=["identity","library_loaded","begin_1","callback_1_1","callback_1_2","joined_1","begin_2","callback_2_1","callback_2_2","joined_2","caller_retained"];
  req(eq(app.trace,trace),"observed serial join order");
  req(Array.isArray(app.workers)&&app.workers.length===2&&Array.isArray(app.callbacks)&&app.callbacks.length===4,"worker and callback inventory");
  const nonce=(g,i)=>g*17+i*11,expected=(g,i)=>g*1000+i*100+nonce(g,i)*3;
  const wf=["generation","machine","pointerBytes","uidMatches","pidMatches","callerEnvBefore","created","workerFlags","joined","globalDeleted","callerEnvAfter","result1","result2"];
  for(let i=0;i<2;i++){
    const w=app.workers[i],g=i+1;
    req(keys(w,wf)&&w.generation===g&&w.machine===62&&w.pointerBytes===8&&w.uidMatches===1&&w.pidMatches===1,"worker native identity");
    req(w.workerFlags===255&&w.callerEnvBefore===1&&w.created===1&&w.joined===1&&w.globalDeleted===1&&w.callerEnvAfter===1,"actual attachment and retirement");
    req(w.result1===expected(g,1)&&w.result2===expected(g,2),"native callback returns");
  }
  for(let i=0;i<4;i++){
    const c=app.callbacks[i],g=Math.floor(i/2)+1,step=i%2+1;
    req(keys(c,["generation","step","nonce","result","threadIdentityVerified"])&&c.generation===g&&c.step===step&&c.threadIdentityVerified===true,"Java callback identity and order");
    req(c.nonce===nonce(g,step)&&c.result===expected(g,step),"Java callback values");
  }
  return {archivedRecordsChecked:1,run:r.run,elfMachine:62,workerCreates:2,actualAttaches:2,actualDetaches:2,joinedWorkers:2,globalReferenceDeletions:2,workerObservationBitsPerGeneration:8,workerFlags:[255,255],javaCallbacks:4,callbackReturns:[1184,1317,2235,2368],observedEvents:11,unexpectedCallbacks:0,callerEnvRetained:true,concurrentWorkersVerified:false,globalReferenceGcVerified:false,gameNativeThreadsTested:false,nativeArm64RuntimeVerified:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkJniThreadsArchiveNegatives(r){
  const cases=[
    ["archive identity",x=>x.job=0],["archive identity",x=>x.aggregate.sourceRevision="wrong"],["archive identity",x=>x.aggregate.run="0"],
    ...["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified","physicalPhonePairVerified","nativeArm64Verified","vulkanPresentationVerified","physicalDisplayVerified","screenshotsRetained","nativeThreadPoolVerified","concurrentWorkersVerified","globalReferenceGcVerified","gameNativeThreadsTested","rawThreadIdsRetained"].map(k=>["scope",x=>x.aggregate[k]=true]),
    ...["syntheticApkBuilt","syntheticApkInstalled","jniWorkerAttachmentVerified","jniCallbackIdentityVerified","jniWorkerRetirementVerified","appResultObserved","probeCompleted"].map(k=>["result summary",x=>x.aggregate[k]=false]),
    ["result summary",x=>x.aggregate.instrumentationResultCode=0],["result summary",x=>x.aggregate.failureStage="jni_threads"],
    ["runtime identity",x=>x.aggregate.runtimeDiagnostic.launcherElfMachine=183],["runtime identity",x=>x.aggregate.accelerationUsable=false],
    ["JNI self-test",x=>x.oracleSelfTest.negativeControlsRejected=86],
    ...["oracleSelfTestPassed","detachedBeforeAndAfterRequired","workerThreadIdentityRequired","callbackReturnValuesRequired","joinBeforeNextGenerationRequired","globalReferenceReleaseRequired","partialNotPromoted"].map(k=>["JNI self-test",x=>x.oracleSelfTest[k]=false]),
    ["inventory self-test",x=>x.inventorySelfTest.missingOrAmbiguousDataRejected=false],
    ["SDK admission policy",x=>x.aggregate.publicSdkInventory.previousBundledInstallRepeated=true],
    ["existing SDK packages",x=>x.aggregate.publicSdkInventory.packages["platforms;android-35"].install={attempted:true}],
    ["system image admission",x=>x.aggregate.publicSdkInventory.finalInventory["system-images;android-35;google_apis;x86_64"].initialDataLayout="raw"],
    ["observed NDK admission",x=>x.aggregate.ndkInventory.before.state="present"],["observed NDK admission",x=>x.aggregate.ndkInventory.install.exitCode=1],["observed NDK admission",x=>x.aggregate.ndkInventory.after.compilerExecutable=false],["observed NDK admission",x=>x.aggregate.ndkInventory.after.revisionMatches=false],
    ...["elfMachine","elfClassBits","elfType","nativeLibraryEntries"].map(k=>["observed signed package identity",x=>x.aggregate.packageIdentity[k]++]),
    ...["librarySha256","apkSha256"].map(k=>["observed signed package identity",x=>x.aggregate.packageIdentity[k]="0".repeat(64)]),
    ["guest identity",x=>x.aggregate.guestIdentity.kernel="aarch64"],
    ...["identityVerified","libraryLoaded","distinctWorkers","callerRetained"].map(k=>["caller and worker lifecycle summary",x=>x.aggregate.application[k]=false]),
    ["caller and worker lifecycle summary",x=>x.aggregate.application.unexpected++],["caller and worker lifecycle summary",x=>x.aggregate.application.activeGeneration++],["caller and worker lifecycle summary",x=>x.aggregate.application.outcome="incomplete"],["caller and worker lifecycle summary",x=>x.aggregate.application.rawThreadId=123],
    ...Array.from({length:11},(_,i)=>["observed serial join order",x=>x.aggregate.application.trace.splice(i,1)]),
    ...[2,3,4,5,6,8,9].map(i=>["observed serial join order",x=>{const t=x.aggregate.application.trace;[t[i],t[i+1]]=[t[i+1],t[i]]}]),
    ["worker and callback inventory",x=>x.aggregate.application.workers.pop()],["worker and callback inventory",x=>x.aggregate.application.callbacks.pop()],
    ["worker native identity",x=>x.aggregate.application.workers.reverse()],["Java callback identity and order",x=>x.aggregate.application.callbacks.reverse()]
  ];
  for(let i=0;i<2;i++){
    for(const k of ["generation","machine","pointerBytes","uidMatches","pidMatches"])cases.push(["worker native identity",x=>x.aggregate.application.workers[i][k]++]);
    cases.push(["worker native identity",x=>x.aggregate.application.workers[i].tid=123]);
    for(const k of ["callerEnvBefore","created","joined","globalDeleted","callerEnvAfter"])cases.push(["actual attachment and retirement",x=>x.aggregate.application.workers[i][k]=0]);
    for(let bit=0;bit<8;bit++)cases.push(["actual attachment and retirement",x=>x.aggregate.application.workers[i].workerFlags^=1<<bit]);
    for(const k of ["result1","result2"])cases.push(["native callback returns",x=>x.aggregate.application.workers[i][k]++]);
  }
  for(let i=0;i<4;i++){
    for(const k of ["generation","step"])cases.push(["Java callback identity and order",x=>x.aggregate.application.callbacks[i][k]++]);
    cases.push(["Java callback identity and order",x=>x.aggregate.application.callbacks[i].threadIdentityVerified=false]);
    cases.push(["Java callback identity and order",x=>x.aggregate.application.callbacks[i].tid=123]);
    for(const k of ["nonce","result"])cases.push(["Java callback values",x=>x.aggregate.application.callbacks[i][k]++]);
  }
  let rejected=0;
  for(const [why,mutate] of cases){
    const copy=JSON.parse(JSON.stringify(r));mutate(copy);let err;
    try{verifyJniThreadsArchive(copy)}catch(e){err=e}
    if(err?.message!=="JNI THREADS: "+why)throw Error("JNI THREADS mutation did not reject: "+why+" / "+err?.message);
    rejected++;
  }
  return rejected;
}

const jniThreadsRecord=JSON.parse(readFileSync(new URL("./evidence/47594048141.json",import.meta.url),"utf8"));
const jniThreadsArchive=verifyJniThreadsArchive(jniThreadsRecord);
const jniThreadsNegatives=checkJniThreadsArchiveNegatives(jniThreadsRecord);
// Batch 31: preserve observed native seek, EOF rewind, buffer contents and package identity.
function verifyNativeAssetArchive(r){
  const req=(ok,why)=>{if(!ok)throw Error("NATIVE ASSETS: "+why)};
  const a=r?.aggregate,t=r?.oracleSelfTest,s=r?.inventorySelfTest;
  const eq=(x,y)=>JSON.stringify(x)===JSON.stringify(y);
  const keys=(v,ks)=>v&&typeof v==="object"&&!Array.isArray(v)&&eq(Object.keys(v).sort(),[...ks].sort());
  const all=(v,ks,value)=>ks.every(k=>v?.[k]===value);
  const hashes=[
    ["57147aa378b2a3c651ea743dfa60e955e262ff7468f0cae233f7cd98e2e29978","66a02d64512758c2bdef912a792a8fb3bf39528390bbc9325753933427a5ff10","59d44f35f22bf0483bbbeb8f5bfd4d245c67f21604f9e32cfaf8c1322d27fab9","b5a1165f731762fe51b29cae987d288ce046eb045f307a1715f9cecaaf1b7822","63b26cf756e34ebe8a129158a06e864cba6dc6fbd4cae9ae8b87a72a79e4e188","da49c6e3743a2fc4090d3bb968fd59cae3ec739768e6bfa4100af87b7d628cbf"],
    ["a65744482ea911eb4d8634e202c0eb66d5ce6e08df7dfe9e52557c80bfe0ad50","c1fd51265200cc4f130166e8dd8142ebddcf41b72d6d0aa6dec3717ed65ad963","2cf52a3047b7e7dbef0cbafab331536d47c2c4c26192a8521de74388ea029a9b","57d99406ea2b8fd30e37cd9b525b712f14adf5b4e1e8b20b16fecb087011272e","ead321eec549cb44c2381cd600e3a62f779da0343491b194a4e53c9e8c438612","614da5a8efc534bef23872378fbfd7b4cd3affd8a16aa69bcabaebc38fca6b1e"]
  ];
  req(r?.run===47595718412&&r.job===145912108884&&r.sourceRevision==="03ddfa76f20249059e724a84492c1f0b9969a3d8"&&a?.run===String(r.run)&&a.sourceRevision===r.sourceRevision&&a.schema===1&&a.evidenceKind==="owned_single_x86_64_app_native_asset_seek","archive identity");
  req(all(a,["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified","physicalPhonePairVerified","nativeArm64Verified","vulkanPresentationVerified","physicalDisplayVerified","screenshotsRetained","assetPerformanceVerified","zeroCopyVerified","concurrentAssetAccessVerified","gameAssetsTested","rawAssetBytesRetained"],false),"scope");
  req(all(a,["syntheticApkBuilt","syntheticApkInstalled","signedAssetInventoryVerified","nativeAssetRandomAccessVerified","nativeAssetEofRewindVerified","nativeAssetWholeBufferVerified","appResultObserved","probeCompleted"],true)&&a.instrumentationResultCode===-1&&a.failureStage===undefined&&a.outcome==="native_asset_seek_eof_rewind_and_whole_buffer_verified","result summary");
  req(a.emulatorVersion==="37.3.10"&&a.accelerationUsable===true&&a.emulatorProvisionExitCode===0&&a.runtimeDiagnostic?.sdkLauncherSelected===true&&a.runtimeDiagnostic?.launcherElfMachine===62&&a.runtimeDiagnostic?.sdkPackageVersion===a.emulatorVersion&&a.runtimeDiagnostic?.runtimeBannerVersion===a.emulatorVersion&&a.runtimeDiagnostic?.versionExitCode===0&&all(a.libpulseRepair,["attempted","installAttempted","verified"],true)&&a.runtimeDiagnostic?.libpulseCheck?.before?.status==="missing"&&a.runtimeDiagnostic?.libpulseCheck?.after?.status==="resolved","runtime identity");
  req(t?.negativeControlsRejected===156&&all(t,["oracleSelfTestPassed","signedAssetInventoryRequired","allSeekModesRequired","nativeEofAndRewindRequired","wholeBufferAndCloseRequired","independentByteDigestsRequired","partialNotPromoted"],true),"native asset self-test");
  req(all(s,["inventoryOraclePassed","noBundledRetry","incompletePackageRejected","missingPackageFailureStops","initialDataLayoutOraclePassed","missingOrAmbiguousDataRejected"],true)&&s.rawSdkOutputRetained===false,"inventory self-test");
  const platform="platforms;android-35",tools="build-tools;35.0.0",image="system-images;android-35;google_apis;x86_64",inv=a.publicSdkInventory,p=inv?.packages,fin=inv?.finalInventory;
  const empty=v=>Array.isArray(v)&&v.length===0;
  const present=(v,rev,jar,layout)=>v?.state==="present"&&v.metadataMatches===true&&eq(v.revision,rev)&&empty(v.missingRequiredFiles)&&empty(v.nonExecutableTools)&&v.platformJarReadable===jar&&v.initialDataLayout===layout;
  req(inv?.policy==="inventory_first_verified_initial_data_layout_no_retry"&&inv.previousBundledInstallRepeated===false&&inv.availableGiBAtStart===83&&inv.outcome==="existing_and_individually_verified_packages"&&a.publicSdkInstallExitCode===undefined&&keys(p,[platform,tools,image])&&keys(fin,[platform,tools,image]),"SDK admission policy");
  req(p[platform].install===null&&p[platform].after===null&&present(p[platform].before,[2,0,0],true,null)&&present(fin[platform],[2,0,0],true,null)&&p[tools].install===null&&p[tools].after===null&&present(p[tools].before,[35,0,0],null,null)&&present(fin[tools],[35,0,0],null,null),"existing SDK packages");
  const x=p[image];
  req(x.before?.state==="absent"&&x.before.metadataMatches===false&&x.before.revision===null&&x.before.initialDataLayout===null&&x.install?.attempted===true&&x.install.exitCode===0&&empty(x.install.categories)&&present(x.after,[9,0,0],null,"official_empty_data_marker")&&present(fin[image],[9,0,0],null,"official_empty_data_marker"),"system image admission");
  const ndk=a.ndkInventory;
  req(keys(ndk,["before","install","after"])&&ndk.before?.state==="absent"&&ndk.before.revisionMatches===false&&ndk.before.compilerExecutable===false&&ndk.install?.attempted===true&&ndk.install.exitCode===0&&empty(ndk.install.categories)&&ndk.after?.state==="present"&&ndk.after.revisionMatches===true&&ndk.after.compilerExecutable===true,"observed NDK admission");
  const id=a.packageIdentity;
  req(keys(id,["elfMachine","elfClassBits","elfType","nativeLibraryEntries","librarySha256","apkSha256"])&&id.elfMachine===62&&id.elfClassBits===64&&id.elfType===3&&id.nativeLibraryEntries===1&&id.librarySha256==="0f405f277cc5ee62ca00d323d6c132ceffe4985ce6a489bae620e9e560c894af"&&id.apkSha256==="97a1670c535486289dce3827790390a2dd6e759e87743377df76162acc90e9ec","observed signed package identity");
  const inventory=a.signedAssetInventory;
  req(Array.isArray(inventory)&&inventory.length===2,"signed asset inventory count");
  for(let i=0;i<2;i++){
    const v=inventory[i];
    req(keys(v,["generation","method","size","sha256"])&&v.generation===i+1&&v.method===[0,8][i]&&v.size===4096&&v.sha256===hashes[i][5],"signed asset inventory entry");
  }
  req(a.guestIdentity?.abi==="x86_64"&&a.guestIdentity.kernel==="x86_64"&&a.guestIdentity.api===35&&a.guestIdentity.bootRuntimeMatches===true,"guest identity");
  const app=a.application;
  req(keys(app,["outcome","identityVerified","libraryLoaded","phases","trace"])&&app.outcome==="pass"&&all(app,["identityVerified","libraryLoaded"],true),"native app summary");
  const trace=["identity","library_loaded","begin_1","native_complete_1","bytes_verified_1","begin_2","native_complete_2","bytes_verified_2","complete"];
  req(eq(app.trace,trace),"observed native generation order");
  req(Array.isArray(app.phases)&&app.phases.length===2,"phase inventory");
  const nf=["machine","pointerBytes","uidMatches","pidMatches","flags","closes","seekSet","seekCur","seekEnd","rewind","eof","tailBytes","randomLength","bufferLength"];
  const reads=[["first",0,257],["set_window",1024,257],["cur_back_window",1152,129],["tail",4023,73],["rewind_window",0,137],["whole_buffer",0,4096]];
  let bytes=0;
  for(let i=0;i<2;i++){
    const phase=app.phases[i],v=phase.native;
    req(keys(phase,["generation","native","reads"])&&phase.generation===i+1,"phase identity");
    req(keys(v,nf)&&v.machine===62&&v.pointerBytes===8&&v.uidMatches===1&&v.pidMatches===1,"native machine and process identity");
    req(v.flags===32767&&v.closes===2&&v.randomLength===4096&&v.bufferLength===4096,"native completion and closure");
    req(v.seekSet===1024&&v.seekCur===1152&&v.seekEnd===4023&&v.rewind===0&&v.eof===0&&v.tailBytes===73,"observed seek EOF and rewind");
    req(Array.isArray(phase.reads)&&phase.reads.length===6,"read inventory");
    for(let j=0;j<6;j++){
      const row=phase.reads[j],[label,o,len]=reads[j];
      req(keys(row,["label","offset","length","matches","otherBytes","sha256"])&&row.label===label&&row.offset===o&&row.length===len&&row.offset+row.length<=4096,"observed native read window");
      req(row.matches===len&&row.otherBytes===0&&row.sha256===hashes[i][j],"exact native asset bytes and digest");
      bytes+=row.matches;
    }
  }
  req(bytes===9898,"byte accounting");
  return {archivedRecordsChecked:1,run:r.run,elfMachine:62,signedAssetEntries:2,storedZipMethod:0,deflatedZipMethod:8,assetBytes:8192,nativeGenerations:2,operationBitsPerGeneration:15,flags:[32767,32767],nativeCloseCalls:4,readObservations:12,exactByteObservations:bytes,otherBytes:0,distinctDigests:12,seekSet:1024,seekCur:1152,seekEnd:4023,eof:0,rewind:0,tailBytesPerAsset:73,wholeBufferBytesPerAsset:4096,observedEvents:9,zeroCopyVerified:false,assetPerformanceVerified:false,concurrentAssetAccessVerified:false,gameAssetsTested:false,nativeArm64RuntimeVerified:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkNativeAssetArchiveNegatives(r){
  const cases=[
    ["archive identity",x=>x.job=0],["archive identity",x=>x.aggregate.sourceRevision="wrong"],["archive identity",x=>x.aggregate.run="0"],
    ...["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified","physicalPhonePairVerified","nativeArm64Verified","vulkanPresentationVerified","physicalDisplayVerified","screenshotsRetained","assetPerformanceVerified","zeroCopyVerified","concurrentAssetAccessVerified","gameAssetsTested","rawAssetBytesRetained"].map(k=>["scope",x=>x.aggregate[k]=true]),
    ...["syntheticApkBuilt","syntheticApkInstalled","signedAssetInventoryVerified","nativeAssetRandomAccessVerified","nativeAssetEofRewindVerified","nativeAssetWholeBufferVerified","appResultObserved","probeCompleted"].map(k=>["result summary",x=>x.aggregate[k]=false]),
    ["result summary",x=>x.aggregate.instrumentationResultCode=0],["result summary",x=>x.aggregate.failureStage="native_assets"],
    ["runtime identity",x=>x.aggregate.runtimeDiagnostic.launcherElfMachine=183],["runtime identity",x=>x.aggregate.accelerationUsable=false],
    ["native asset self-test",x=>x.oracleSelfTest.negativeControlsRejected=155],
    ...["oracleSelfTestPassed","signedAssetInventoryRequired","allSeekModesRequired","nativeEofAndRewindRequired","wholeBufferAndCloseRequired","independentByteDigestsRequired","partialNotPromoted"].map(k=>["native asset self-test",x=>x.oracleSelfTest[k]=false]),
    ["inventory self-test",x=>x.inventorySelfTest.missingOrAmbiguousDataRejected=false],
    ["SDK admission policy",x=>x.aggregate.publicSdkInventory.previousBundledInstallRepeated=true],
    ["existing SDK packages",x=>x.aggregate.publicSdkInventory.packages["platforms;android-35"].install={attempted:true}],
    ["system image admission",x=>x.aggregate.publicSdkInventory.finalInventory["system-images;android-35;google_apis;x86_64"].initialDataLayout="raw"],
    ["observed NDK admission",x=>x.aggregate.ndkInventory.before.state="present"],["observed NDK admission",x=>x.aggregate.ndkInventory.install.exitCode=1],["observed NDK admission",x=>x.aggregate.ndkInventory.after.compilerExecutable=false],["observed NDK admission",x=>x.aggregate.ndkInventory.after.revisionMatches=false],
    ...["elfMachine","elfClassBits","elfType","nativeLibraryEntries"].map(k=>["observed signed package identity",x=>x.aggregate.packageIdentity[k]++]),
    ...["librarySha256","apkSha256"].map(k=>["observed signed package identity",x=>x.aggregate.packageIdentity[k]="0".repeat(64)]),
    ["signed asset inventory count",x=>x.aggregate.signedAssetInventory.pop()],
    ["signed asset inventory entry",x=>x.aggregate.signedAssetInventory.reverse()],
    ["guest identity",x=>x.aggregate.guestIdentity.kernel="aarch64"],
    ["native app summary",x=>x.aggregate.application.identityVerified=false],["native app summary",x=>x.aggregate.application.libraryLoaded=false],
    ["native app summary",x=>x.aggregate.application.outcome="incomplete"],["native app summary",x=>x.aggregate.application.rawData=[]],
    ...Array.from({length:9},(_,i)=>["observed native generation order",x=>x.aggregate.application.trace.splice(i,1)]),
    ...[2,3,4,5,6,7].map(i=>["observed native generation order",x=>{const t=x.aggregate.application.trace;[t[i],t[i+1]]=[t[i+1],t[i]]}]),
    ["phase inventory",x=>x.aggregate.application.phases.pop()],["phase inventory",x=>x.aggregate.application.phases.push(x.aggregate.application.phases[0])],
    ["phase identity",x=>x.aggregate.application.phases.reverse()]
  ];
  for(let i=0;i<2;i++){
    for(const k of ["generation","method","size"])cases.push(["signed asset inventory entry",x=>x.aggregate.signedAssetInventory[i][k]++]);
    cases.push(["signed asset inventory entry",x=>x.aggregate.signedAssetInventory[i].sha256="0".repeat(64)]);
    cases.push(["signed asset inventory entry",x=>x.aggregate.signedAssetInventory[i].rawData=[]]);
    cases.push(["phase identity",x=>x.aggregate.application.phases[i].generation++]);
    for(const k of ["machine","pointerBytes","uidMatches","pidMatches"])cases.push(["native machine and process identity",x=>x.aggregate.application.phases[i].native[k]++]);
    cases.push(["native machine and process identity",x=>x.aggregate.application.phases[i].native.pointer=123]);
    for(const k of ["closes","randomLength","bufferLength"])cases.push(["native completion and closure",x=>x.aggregate.application.phases[i].native[k]++]);
    for(let bit=0;bit<15;bit++)cases.push(["native completion and closure",x=>x.aggregate.application.phases[i].native.flags^=1<<bit]);
    for(const k of ["seekSet","seekCur","seekEnd","rewind","eof","tailBytes"])cases.push(["observed seek EOF and rewind",x=>x.aggregate.application.phases[i].native[k]++]);
    cases.push(["read inventory",x=>x.aggregate.application.phases[i].reads.pop()]);
    cases.push(["observed native read window",x=>x.aggregate.application.phases[i].reads.reverse()]);
    for(let j=0;j<6;j++){
      for(const k of ["offset","length"])cases.push(["observed native read window",x=>x.aggregate.application.phases[i].reads[j][k]++]);
      cases.push(["observed native read window",x=>x.aggregate.application.phases[i].reads[j].label="wrong"]);
      cases.push(["observed native read window",x=>x.aggregate.application.phases[i].reads[j].rawBytes=[]]);
      for(const k of ["matches","otherBytes"])cases.push(["exact native asset bytes and digest",x=>x.aggregate.application.phases[i].reads[j][k]++]);
      cases.push(["exact native asset bytes and digest",x=>x.aggregate.application.phases[i].reads[j].sha256="0".repeat(64)]);
    }
  }
  let rejected=0;
  for(const [why,mutate] of cases){
    const copy=JSON.parse(JSON.stringify(r));mutate(copy);let err;
    try{verifyNativeAssetArchive(copy)}catch(e){err=e}
    if(err?.message!=="NATIVE ASSETS: "+why)throw Error("NATIVE ASSETS mutation did not reject: "+why+" / "+err?.message);
    rejected++;
  }
  return rejected;
}

const nativeAssetRecord=JSON.parse(readFileSync(new URL("./evidence/47595718412.json",import.meta.url),"utf8"));
const nativeAssetArchive=verifyNativeAssetArchive(nativeAssetRecord);
const nativeAssetNegatives=checkNativeAssetArchiveNegatives(nativeAssetRecord);
// Batch 32: preserve actual native condition predicate, timeout, exact payloads and cleanup.
function verifyNativeSyncArchive(r){
  const req=(ok,why)=>{if(!ok)throw Error("NATIVE SYNC: "+why)};
  const a=r?.aggregate,t=r?.oracleSelfTest,s=r?.inventorySelfTest;
  const eq=(x,y)=>JSON.stringify(x)===JSON.stringify(y);
  const keys=(v,ks)=>v&&typeof v==="object"&&!Array.isArray(v)&&eq(Object.keys(v).sort(),[...ks].sort());
  const all=(v,ks,value)=>ks.every(k=>v?.[k]===value);
  req(r?.run===47597523016&&r.job===145917905741&&r.sourceRevision==="19d92df0372face3f1aaa6cf0eba990f130783c9"&&a?.run===String(r.run)&&a.sourceRevision===r.sourceRevision&&a.schema===1&&a.evidenceKind==="owned_single_x86_64_app_native_sync","archive identity");
  req(all(a,["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified","physicalPhonePairVerified","nativeArm64Verified","vulkanPresentationVerified","physicalDisplayVerified","screenshotsRetained","nativeThreadPoolVerified","lockFreeOrderingVerified","schedulerPerformanceVerified","gameNativeThreadsTested","rawThreadIdsRetained","rawPayloadRetained"],false),"scope");
  req(all(a,["syntheticApkBuilt","syntheticApkInstalled","nativeConditionHandoffVerified","nativeMonotonicTimeoutVerified","nativeSyncRetirementVerified","appResultObserved","probeCompleted"],true)&&a.instrumentationResultCode===-1&&a.failureStage===undefined&&a.outcome==="native_condition_empty_wake_timeout_payload_handoff_retirement_verified","result summary");
  req(a.emulatorVersion==="37.3.10"&&a.accelerationUsable===true&&a.emulatorProvisionExitCode===0&&a.runtimeDiagnostic?.sdkLauncherSelected===true&&a.runtimeDiagnostic?.launcherElfMachine===62&&a.runtimeDiagnostic?.sdkPackageVersion===a.emulatorVersion&&a.runtimeDiagnostic?.runtimeBannerVersion===a.emulatorVersion&&a.runtimeDiagnostic?.versionExitCode===0&&all(a.libpulseRepair,["attempted","installAttempted","verified"],true)&&a.runtimeDiagnostic?.libpulseCheck?.before?.status==="missing"&&a.runtimeDiagnostic?.libpulseCheck?.after?.status==="resolved","runtime identity");
  req(t?.negativeControlsRejected===86&&all(t,["oracleSelfTestPassed","emptySignalNotWorkRequired","monotonicTimeoutRequired","twoPayloadChecksumsRequired","joinBeforeDestroyRequired","partialNotPromoted"],true),"native sync self-test");
  req(all(s,["inventoryOraclePassed","noBundledRetry","incompletePackageRejected","missingPackageFailureStops","initialDataLayoutOraclePassed","missingOrAmbiguousDataRejected"],true)&&s.rawSdkOutputRetained===false,"inventory self-test");
  const platform="platforms;android-35",tools="build-tools;35.0.0",image="system-images;android-35;google_apis;x86_64",inv=a.publicSdkInventory,p=inv?.packages,fin=inv?.finalInventory;
  const empty=v=>Array.isArray(v)&&v.length===0;
  const present=(v,rev,jar,layout)=>v?.state==="present"&&v.metadataMatches===true&&eq(v.revision,rev)&&empty(v.missingRequiredFiles)&&empty(v.nonExecutableTools)&&v.platformJarReadable===jar&&v.initialDataLayout===layout;
  req(inv?.policy==="inventory_first_verified_initial_data_layout_no_retry"&&inv.previousBundledInstallRepeated===false&&inv.availableGiBAtStart===83&&inv.outcome==="existing_and_individually_verified_packages"&&a.publicSdkInstallExitCode===undefined&&keys(p,[platform,tools,image])&&keys(fin,[platform,tools,image]),"SDK admission policy");
  req(p[platform].install===null&&p[platform].after===null&&present(p[platform].before,[2,0,0],true,null)&&present(fin[platform],[2,0,0],true,null)&&p[tools].install===null&&p[tools].after===null&&present(p[tools].before,[35,0,0],null,null)&&present(fin[tools],[35,0,0],null,null),"existing SDK packages");
  const x=p[image];
  req(x.before?.state==="absent"&&x.before.metadataMatches===false&&x.before.revision===null&&x.before.initialDataLayout===null&&x.install?.attempted===true&&x.install.exitCode===0&&empty(x.install.categories)&&present(x.after,[9,0,0],null,"official_empty_data_marker")&&present(fin[image],[9,0,0],null,"official_empty_data_marker"),"system image admission");
  const ndk=a.ndkInventory;
  req(keys(ndk,["before","install","after"])&&ndk.before?.state==="absent"&&ndk.before.revisionMatches===false&&ndk.before.compilerExecutable===false&&ndk.install?.attempted===true&&ndk.install.exitCode===0&&empty(ndk.install.categories)&&ndk.after?.state==="present"&&ndk.after.revisionMatches===true&&ndk.after.compilerExecutable===true,"observed NDK admission");
  const id=a.packageIdentity;
  req(keys(id,["elfMachine","elfClassBits","elfType","nativeLibraryEntries","librarySha256","apkSha256"])&&id.elfMachine===62&&id.elfClassBits===64&&id.elfType===3&&id.nativeLibraryEntries===1&&id.librarySha256==="d1217486465cfd980b91622cc10a22385774db3738cc91638e0b6498f2cd1428"&&id.apkSha256==="d48034b21f327d852e490f2bf64ecbf89380194dc8cff680e89ec528ca1074ea","observed signed package identity");
  req(a.guestIdentity?.abi==="x86_64"&&a.guestIdentity.kernel==="x86_64"&&a.guestIdentity.api===35&&a.guestIdentity.bootRuntimeMatches===true,"guest identity");
  const app=a.application,v=app?.native;
  req(keys(app,["outcome","identityVerified","libraryLoaded","javaCallerRetained","native","trace"])&&app.outcome==="pass"&&all(app,["identityVerified","libraryLoaded","javaCallerRetained"],true),"native app summary");
  req(keys(v,["machine","pointerBytes","uidMatches","pidMatches","monotonicClock","workerDistinct","workerIdentity","emptyWake","timeoutVerified","timeoutMs","consumed","pending","matches1","matches2","hash1","hash2","created","joined","workerCondDestroyed","callerCondDestroyed","mutexDestroyed","condAttrDestroyed","callerUnlocked","eventCount"]),"native record shape");
  req(v.machine===62&&v.pointerBytes===8&&all(v,["uidMatches","pidMatches","workerDistinct","workerIdentity"],1),"native worker identity");
  req(all(v,["monotonicClock","emptyWake","timeoutVerified"],1)&&v.timeoutMs===200,"observed empty wake and timeout");
  const checksum=g=>{
    let h=2166136261;
    for(let i=0;i<1024;i++)h=Math.imul(h^((g*71+i*13+Math.floor(i/17)*29)&255),16777619)>>>0;
    return h;
  };
  req(v.consumed===2&&v.pending===0&&v.matches1===1024&&v.matches2===1024&&v.hash1===612350729&&v.hash2===4184588677&&v.hash1===checksum(1)&&v.hash2===checksum(2),"exact payload handoff");
  req(all(v,["created","joined","workerCondDestroyed","callerCondDestroyed","mutexDestroyed","condAttrDestroyed","callerUnlocked"],1),"join and synchronization cleanup");
  req(v.eventCount===15&&eq(app.trace,Array.from({length:15},(_,i)=>i+1)),"observed synchronization order");
  return {archivedRecordsChecked:1,run:r.run,elfMachine:62,nativeWorkerCreates:1,emptySignalWakeVerified:true,monotonicTimeoutMs:200,payloadsConsumed:2,pendingPayloads:0,exactByteComparisons:2048,payloadChecksums:[612350729,4184588677],workerJoins:1,conditionsDestroyed:2,mutexDestroyed:true,callerUnlocked:true,javaCallerRetained:true,observedEvents:15,lockFreeOrderingVerified:false,schedulerPerformanceVerified:false,gameNativeThreadsTested:false,nativeArm64RuntimeVerified:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkNativeSyncArchiveNegatives(r){
  const cases=[
    ["archive identity",x=>x.job=0],["archive identity",x=>x.aggregate.sourceRevision="wrong"],["archive identity",x=>x.aggregate.run="0"],
    ...["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified","physicalPhonePairVerified","nativeArm64Verified","vulkanPresentationVerified","physicalDisplayVerified","screenshotsRetained","nativeThreadPoolVerified","lockFreeOrderingVerified","schedulerPerformanceVerified","gameNativeThreadsTested","rawThreadIdsRetained","rawPayloadRetained"].map(k=>["scope",x=>x.aggregate[k]=true]),
    ...["syntheticApkBuilt","syntheticApkInstalled","nativeConditionHandoffVerified","nativeMonotonicTimeoutVerified","nativeSyncRetirementVerified","appResultObserved","probeCompleted"].map(k=>["result summary",x=>x.aggregate[k]=false]),
    ["result summary",x=>x.aggregate.instrumentationResultCode=0],["result summary",x=>x.aggregate.failureStage="native_sync"],
    ["runtime identity",x=>x.aggregate.runtimeDiagnostic.launcherElfMachine=183],["runtime identity",x=>x.aggregate.accelerationUsable=false],
    ["native sync self-test",x=>x.oracleSelfTest.negativeControlsRejected=85],
    ...["oracleSelfTestPassed","emptySignalNotWorkRequired","monotonicTimeoutRequired","twoPayloadChecksumsRequired","joinBeforeDestroyRequired","partialNotPromoted"].map(k=>["native sync self-test",x=>x.oracleSelfTest[k]=false]),
    ["inventory self-test",x=>x.inventorySelfTest.missingOrAmbiguousDataRejected=false],
    ["SDK admission policy",x=>x.aggregate.publicSdkInventory.previousBundledInstallRepeated=true],
    ["existing SDK packages",x=>x.aggregate.publicSdkInventory.packages["platforms;android-35"].install={attempted:true}],
    ["system image admission",x=>x.aggregate.publicSdkInventory.finalInventory["system-images;android-35;google_apis;x86_64"].initialDataLayout="raw"],
    ["observed NDK admission",x=>x.aggregate.ndkInventory.before.state="present"],["observed NDK admission",x=>x.aggregate.ndkInventory.install.exitCode=1],["observed NDK admission",x=>x.aggregate.ndkInventory.after.compilerExecutable=false],["observed NDK admission",x=>x.aggregate.ndkInventory.after.revisionMatches=false],
    ...["elfMachine","elfClassBits","elfType","nativeLibraryEntries"].map(k=>["observed signed package identity",x=>x.aggregate.packageIdentity[k]++]),
    ...["librarySha256","apkSha256"].map(k=>["observed signed package identity",x=>x.aggregate.packageIdentity[k]="0".repeat(64)]),
    ["guest identity",x=>x.aggregate.guestIdentity.kernel="aarch64"],
    ...["identityVerified","libraryLoaded","javaCallerRetained"].map(k=>["native app summary",x=>x.aggregate.application[k]=false]),
    ["native app summary",x=>x.aggregate.application.outcome="incomplete"],["native app summary",x=>x.aggregate.application.rawPayload=[]],
    ...Object.keys(r.aggregate.application.native).map(k=>["native record shape",x=>delete x.aggregate.application.native[k]]),
    ["native record shape",x=>x.aggregate.application.native.tid=123],
    ...["machine","pointerBytes","uidMatches","pidMatches","workerDistinct","workerIdentity"].map(k=>["native worker identity",x=>x.aggregate.application.native[k]++]),
    ...["monotonicClock","emptyWake","timeoutVerified"].map(k=>["observed empty wake and timeout",x=>x.aggregate.application.native[k]=0]),
    ...[0,199,201,5001].map(v=>["observed empty wake and timeout",x=>x.aggregate.application.native.timeoutMs=v]),
    ...["consumed","pending","matches1","matches2","hash1","hash2"].map(k=>["exact payload handoff",x=>x.aggregate.application.native[k]++]),
    ["exact payload handoff",x=>{const v=x.aggregate.application.native;[v.hash1,v.hash2]=[v.hash2,v.hash1]}],
    ...["created","joined","workerCondDestroyed","callerCondDestroyed","mutexDestroyed","condAttrDestroyed","callerUnlocked"].map(k=>["join and synchronization cleanup",x=>x.aggregate.application.native[k]=0]),
    ["observed synchronization order",x=>x.aggregate.application.native.eventCount--],
    ...Array.from({length:15},(_,i)=>["observed synchronization order",x=>x.aggregate.application.trace.splice(i,1)]),
    ...Array.from({length:14},(_,i)=>["observed synchronization order",x=>{const t=x.aggregate.application.trace;[t[i],t[i+1]]=[t[i+1],t[i]]}])
  ];
  let rejected=0;
  for(const [why,mutate] of cases){
    const copy=JSON.parse(JSON.stringify(r));mutate(copy);let err;
    try{verifyNativeSyncArchive(copy)}catch(e){err=e}
    if(err?.message!=="NATIVE SYNC: "+why)throw Error("NATIVE SYNC mutation did not reject: "+why+" / "+err?.message);
    rejected++;
  }
  return rejected;
}

const nativeSyncRecord=JSON.parse(readFileSync(new URL("./evidence/47597523016.json",import.meta.url),"utf8"));
const nativeSyncArchive=verifyNativeSyncArchive(nativeSyncRecord);
const nativeSyncNegatives=checkNativeSyncArchiveNegatives(nativeSyncRecord);
// Batch 33: preserve actual shared EGL texture update, surviving context draw and cleanup.
function verifyEglSharedArchive(r){
  const req=(ok,why)=>{if(!ok)throw Error("EGL SHARED: "+why)};
  const a=r?.aggregate,t=r?.oracleSelfTest,s=r?.inventorySelfTest;
  const eq=(x,y)=>JSON.stringify(x)===JSON.stringify(y);
  const keys=(v,ks)=>v&&typeof v==="object"&&!Array.isArray(v)&&eq(Object.keys(v).sort(),[...ks].sort());
  const all=(v,ks,value)=>ks.every(k=>v?.[k]===value);
  req(r?.run===47599240316&&r.job===145923382853&&r.sourceRevision==="13e5ddbbcabf26e53878ec214107b2338c229a0e"&&a?.run===String(r.run)&&a.sourceRevision===r.sourceRevision&&a.schema===1&&a.evidenceKind==="owned_single_x86_64_app_egl_shared_context","archive identity");
  req(all(a,["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified","physicalPhonePairVerified","nativeArm64Verified","vulkanPresentationVerified","physicalDisplayVerified","screenshotsRetained","concurrentContextExecutionVerified","physicalGpuVerified","gameRendererTested","rawPixelsRetained"],false),"scope");
  req(all(a,["syntheticApkBuilt","syntheticApkInstalled","eglSharedObjectVisibilityVerified","eglSharedTextureUpdateVerified","eglSurvivingContextVerified","appResultObserved","probeCompleted"],true)&&a.instrumentationResultCode===-1&&a.failureStage===undefined&&a.outcome==="egl_shared_texture_update_surviving_context_readback_verified","result summary");
  req(a.emulatorVersion==="37.3.10"&&a.accelerationUsable===true&&a.emulatorProvisionExitCode===0&&a.runtimeDiagnostic?.sdkLauncherSelected===true&&a.runtimeDiagnostic?.launcherElfMachine===62&&a.runtimeDiagnostic?.sdkPackageVersion===a.emulatorVersion&&a.runtimeDiagnostic?.runtimeBannerVersion===a.emulatorVersion&&a.runtimeDiagnostic?.versionExitCode===0&&all(a.libpulseRepair,["attempted","installAttempted","verified"],true)&&a.runtimeDiagnostic?.libpulseCheck?.before?.status==="missing"&&a.runtimeDiagnostic?.libpulseCheck?.after?.status==="resolved","runtime identity");
  req(t?.negativeControlsRejected===117&&all(t,["oracleSelfTestPassed","sharedObjectHandoffRequired","singleAllocationAndUpdateRequired","survivingContextReadbackRequired","exactPixelDigestsRequired","partialNotPromoted"],true),"EGL shared self-test");
  req(all(s,["inventoryOraclePassed","noBundledRetry","incompletePackageRejected","missingPackageFailureStops","initialDataLayoutOraclePassed","missingOrAmbiguousDataRejected"],true)&&s.rawSdkOutputRetained===false,"inventory self-test");
  const platform="platforms;android-35",tools="build-tools;35.0.0",image="system-images;android-35;google_apis;x86_64",inv=a.publicSdkInventory,p=inv?.packages,fin=inv?.finalInventory;
  const empty=v=>Array.isArray(v)&&v.length===0;
  const present=(v,rev,jar,layout)=>v?.state==="present"&&v.metadataMatches===true&&eq(v.revision,rev)&&empty(v.missingRequiredFiles)&&empty(v.nonExecutableTools)&&v.platformJarReadable===jar&&v.initialDataLayout===layout;
  req(inv?.policy==="inventory_first_verified_initial_data_layout_no_retry"&&inv.previousBundledInstallRepeated===false&&inv.availableGiBAtStart===83&&inv.outcome==="existing_and_individually_verified_packages"&&a.publicSdkInstallExitCode===undefined&&keys(p,[platform,tools,image])&&keys(fin,[platform,tools,image]),"SDK admission policy");
  req(p[platform].install===null&&p[platform].after===null&&present(p[platform].before,[2,0,0],true,null)&&present(fin[platform],[2,0,0],true,null)&&p[tools].install===null&&p[tools].after===null&&present(p[tools].before,[35,0,0],null,null)&&present(fin[tools],[35,0,0],null,null),"existing SDK packages");
  const x=p[image];
  req(x.before?.state==="absent"&&x.before.metadataMatches===false&&x.before.revision===null&&x.before.initialDataLayout===null&&x.install?.attempted===true&&x.install.exitCode===0&&empty(x.install.categories)&&present(x.after,[9,0,0],null,"official_empty_data_marker")&&present(fin[image],[9,0,0],null,"official_empty_data_marker"),"system image admission");
  req(a.guestIdentity?.abi==="x86_64"&&a.guestIdentity.kernel==="x86_64"&&a.guestIdentity.api===35&&a.guestIdentity.bootRuntimeMatches===true,"guest identity");
  const app=a.application;
  req(keys(app,["outcome","eglError","glError","eglMajor","eglMinor","clientA","clientB","trace","draws","allocations","initialUploads","updates","binds","unbinds","contextDestroys","surfaceDestroys"])&&app.outcome==="pass","application shape");
  req(app.eglError===12288&&app.glError===0&&app.eglMajor===1&&app.eglMinor===4&&app.clientA===3&&app.clientB===3,"observed EGL versions and errors");
  req(app.allocations===1&&app.initialUploads===1&&app.updates===1,"single shared allocation and update");
  req(app.binds===4&&app.unbinds===4&&app.contextDestroys===2&&app.surfaceDestroys===2,"context and surface lifecycle counts");
  const trace=["identity","config_verified","created_a","bind_a1","objects_created","draw_a1","unbind_a1","created_shared_b","bind_b1","b_initial_program_zero","b_shared_objects_live","draw_b1","texture_updated_b","draw_b2","unbind_b1","bind_a2","draw_a2","unbind_a2","surface_a_destroyed","context_a_destroyed","bind_b3","b_surviving_objects_live","draw_b3","unbind_b3","surface_b_destroyed","context_b_destroyed","display_terminated","thread_released","no_current"];
  req(eq(app.trace,trace),"observed shared context order");
  req(Array.isArray(app.draws)&&app.draws.length===5,"draw inventory");
  const expected=[["a1",1],["b1",1],["b2",2],["a2",2],["b3",2]];
  const hashes=["f244dc2a7a61960cbad1f603961e4f324ec4f444367ca589744b3e60531f22e9","bfae1f8d944bf3e853321a919d2258c2ede7bf65e92976b2c8496a65f7255300"];
  let pixels=0;
  for(let i=0;i<5;i++){
    const d=app.draws[i],[label,palette]=expected[i];
    req(keys(d,["label","palette","quadrantMatches","otherPixels","oppositePixels","sha256"])&&d.label===label&&d.palette===palette,"draw phase identity");
    req(eq(d.quadrantMatches,[256,256,256,256])&&d.otherPixels===0&&d.oppositePixels===0&&d.sha256===hashes[palette-1],"exact shared texture readback");
    pixels+=d.quadrantMatches.reduce((x,y)=>x+y,0);
  }
  req(pixels===5120,"pixel accounting");
  return {archivedRecordsChecked:1,run:r.run,eglVersion:"1.4",clientVersions:[3,3],sharedContexts:2,draws:5,exactPixelObservations:pixels,otherPixels:0,oppositePixels:0,distinctDigests:2,allocationSets:1,initialUploads:1,textureUpdates:1,binds:4,unbinds:4,contextsDestroyed:2,surfacesDestroyed:2,survivingContextReadbacks:1,observedEvents:29,concurrentContextExecutionVerified:false,physicalGpuVerified:false,gameRendererTested:false,nativeArm64RuntimeVerified:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkEglSharedArchiveNegatives(r){
  const cases=[
    ["archive identity",x=>x.job=0],["archive identity",x=>x.aggregate.sourceRevision="wrong"],["archive identity",x=>x.aggregate.run="0"],
    ...["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified","physicalPhonePairVerified","nativeArm64Verified","vulkanPresentationVerified","physicalDisplayVerified","screenshotsRetained","concurrentContextExecutionVerified","physicalGpuVerified","gameRendererTested","rawPixelsRetained"].map(k=>["scope",x=>x.aggregate[k]=true]),
    ...["syntheticApkBuilt","syntheticApkInstalled","eglSharedObjectVisibilityVerified","eglSharedTextureUpdateVerified","eglSurvivingContextVerified","appResultObserved","probeCompleted"].map(k=>["result summary",x=>x.aggregate[k]=false]),
    ["result summary",x=>x.aggregate.instrumentationResultCode=0],["result summary",x=>x.aggregate.failureStage="egl_shared"],
    ["runtime identity",x=>x.aggregate.runtimeDiagnostic.launcherElfMachine=183],["runtime identity",x=>x.aggregate.accelerationUsable=false],
    ["EGL shared self-test",x=>x.oracleSelfTest.negativeControlsRejected=116],
    ...["oracleSelfTestPassed","sharedObjectHandoffRequired","singleAllocationAndUpdateRequired","survivingContextReadbackRequired","exactPixelDigestsRequired","partialNotPromoted"].map(k=>["EGL shared self-test",x=>x.oracleSelfTest[k]=false]),
    ["inventory self-test",x=>x.inventorySelfTest.missingOrAmbiguousDataRejected=false],
    ["SDK admission policy",x=>x.aggregate.publicSdkInventory.previousBundledInstallRepeated=true],
    ["existing SDK packages",x=>x.aggregate.publicSdkInventory.packages["platforms;android-35"].install={attempted:true}],
    ["system image admission",x=>x.aggregate.publicSdkInventory.finalInventory["system-images;android-35;google_apis;x86_64"].initialDataLayout="raw"],
    ["guest identity",x=>x.aggregate.guestIdentity.kernel="aarch64"],
    ...Object.keys(r.aggregate.application).map(k=>["application shape",x=>delete x.aggregate.application[k]]),
    ["application shape",x=>x.aggregate.application.outcome="incomplete"],["application shape",x=>x.aggregate.application.rawPixels=[]],
    ...["eglError","glError","eglMajor","eglMinor","clientA","clientB"].map(k=>["observed EGL versions and errors",x=>x.aggregate.application[k]++]),
    ...["allocations","initialUploads","updates"].map(k=>["single shared allocation and update",x=>x.aggregate.application[k]++]),
    ...["binds","unbinds","contextDestroys","surfaceDestroys"].map(k=>["context and surface lifecycle counts",x=>x.aggregate.application[k]--]),
    ...Array.from({length:29},(_,i)=>["observed shared context order",x=>x.aggregate.application.trace.splice(i,1)]),
    ...Array.from({length:28},(_,i)=>["observed shared context order",x=>{const t=x.aggregate.application.trace;[t[i],t[i+1]]=[t[i+1],t[i]]}]),
    ["draw inventory",x=>x.aggregate.application.draws.pop()],
    ["draw inventory",x=>x.aggregate.application.draws.push(x.aggregate.application.draws[0])],
    ["draw phase identity",x=>x.aggregate.application.draws.reverse()]
  ];
  for(let i=0;i<5;i++){
    for(const k of ["label","palette"])cases.push(["draw phase identity",x=>x.aggregate.application.draws[i][k]=k==="label"?"wrong":0]);
    cases.push(["draw phase identity",x=>x.aggregate.application.draws[i].textureName=123]);
    for(let q=0;q<4;q++)cases.push(["exact shared texture readback",x=>x.aggregate.application.draws[i].quadrantMatches[q]--]);
    for(const k of ["otherPixels","oppositePixels"])cases.push(["exact shared texture readback",x=>x.aggregate.application.draws[i][k]++]);
    cases.push(["exact shared texture readback",x=>x.aggregate.application.draws[i].sha256="0".repeat(64)]);
  }
  let rejected=0;
  for(const [why,mutate] of cases){
    const copy=JSON.parse(JSON.stringify(r));mutate(copy);let err;
    try{verifyEglSharedArchive(copy)}catch(e){err=e}
    if(err?.message!=="EGL SHARED: "+why)throw Error("EGL SHARED mutation did not reject: "+why+" / "+err?.message);
    rejected++;
  }
  return rejected;
}

const eglSharedRecord=JSON.parse(readFileSync(new URL("./evidence/47599240316.json",import.meta.url),"utf8"));
const eglSharedArchive=verifyEglSharedArchive(eglSharedRecord);
const eglSharedNegatives=checkEglSharedArchiveNegatives(eglSharedRecord);
// Batch 34: archive the observed failure, never promote the missing-attachment status to clear rejection or depth rendering.
function verifyEglDepthPartialArchive(r){
  const req=(ok,why)=>{if(!ok)throw Error("EGL DEPTH PARTIAL: "+why)};
  const a=r?.aggregate,t=r?.oracleSelfTest,s=r?.inventorySelfTest;
  const eq=(x,y)=>JSON.stringify(x)===JSON.stringify(y);
  const keys=(v,ks)=>v&&typeof v==="object"&&!Array.isArray(v)&&eq(Object.keys(v).sort(),[...ks].sort());
  const all=(v,ks,value)=>ks.every(k=>v?.[k]===value);
  req(r?.run===47600879687&&r.job===145928580505&&r.sourceRevision==="92dd731a0aad57abc37b1984d42d07288d9430be"&&a?.run===String(r.run)&&a.sourceRevision===r.sourceRevision&&a.schema===1&&a.evidenceKind==="owned_single_x86_64_app_egl_depth_texture","archive identity");
  req(all(a,["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified","physicalPhonePairVerified","nativeArm64Verified","vulkanPresentationVerified","physicalDisplayVerified","screenshotsRetained","physicalGpuVerified","gameRendererTested","rawPixelsRetained"],false),"scope");
  req(all(a,["syntheticApkBuilt","syntheticApkInstalled","appResultObserved"],true)&&all(a,["incompleteFramebufferRejected","depthOcclusionVerified","depthOnlyClearVerified","renderToTextureVerified","probeCompleted"],false)&&a.instrumentationResultCode===0&&a.failureStage==="egl_depth_instrumentation"&&a.outcome==="egl_depth_oracle_failed","no partial promotion");
  req(a.emulatorVersion==="37.3.10"&&a.accelerationUsable===true&&a.emulatorProvisionExitCode===0&&a.runtimeDiagnostic?.sdkLauncherSelected===true&&a.runtimeDiagnostic?.launcherElfMachine===62&&a.runtimeDiagnostic?.sdkPackageVersion===a.emulatorVersion&&a.runtimeDiagnostic?.runtimeBannerVersion===a.emulatorVersion&&a.runtimeDiagnostic?.versionExitCode===0&&all(a.libpulseRepair,["attempted","installAttempted","verified"],true)&&a.runtimeDiagnostic?.libpulseCheck?.before?.status==="missing"&&a.runtimeDiagnostic?.libpulseCheck?.after?.status==="resolved","runtime identity");
  req(t?.negativeControlsRejected===137&&all(t,["oracleSelfTestPassed","incompleteFboRejectionRequired","depthDisabledControlRequired","depthOcclusionRequired","depthOnlyClearPreservationRequired","separateTargetSamplingRequired","exactSpatialDigestsRequired","partialNotPromoted"],true),"depth self-test");
  req(all(s,["inventoryOraclePassed","noBundledRetry","incompletePackageRejected","missingPackageFailureStops","initialDataLayoutOraclePassed","missingOrAmbiguousDataRejected"],true)&&s.rawSdkOutputRetained===false,"inventory self-test");
  const platform="platforms;android-35",tools="build-tools;35.0.0",image="system-images;android-35;google_apis;x86_64",inv=a.publicSdkInventory,p=inv?.packages,fin=inv?.finalInventory;
  const empty=v=>Array.isArray(v)&&v.length===0;
  const present=(v,rev,jar,layout)=>v?.state==="present"&&v.metadataMatches===true&&eq(v.revision,rev)&&empty(v.missingRequiredFiles)&&empty(v.nonExecutableTools)&&v.platformJarReadable===jar&&v.initialDataLayout===layout;
  req(inv?.policy==="inventory_first_verified_initial_data_layout_no_retry"&&inv.previousBundledInstallRepeated===false&&inv.availableGiBAtStart===83&&inv.outcome==="existing_and_individually_verified_packages"&&a.publicSdkInstallExitCode===undefined&&keys(p,[platform,tools,image])&&keys(fin,[platform,tools,image]),"SDK admission policy");
  req(p[platform].install===null&&p[platform].after===null&&present(p[platform].before,[2,0,0],true,null)&&present(fin[platform],[2,0,0],true,null)&&p[tools].install===null&&p[tools].after===null&&present(p[tools].before,[35,0,0],null,null)&&present(fin[tools],[35,0,0],null,null),"existing SDK packages");
  const x=p[image];
  req(x.before?.state==="absent"&&x.before.metadataMatches===false&&x.before.revision===null&&x.before.initialDataLayout===null&&x.install?.attempted===true&&x.install.exitCode===0&&empty(x.install.categories)&&present(x.after,[9,0,0],null,"official_empty_data_marker")&&present(fin[image],[9,0,0],null,"official_empty_data_marker"),"system image admission");
  req(a.guestIdentity?.abi==="x86_64"&&a.guestIdentity.kernel==="x86_64"&&a.guestIdentity.api===35&&a.guestIdentity.bootRuntimeMatches===true,"guest identity");
  const app=a.application;
  req(keys(app,["eglError","glError","eglMajor","eglMinor","clientVersion","emptyStatus","incompleteClearError","outcome","trace","draws","solidDraws","sampleDraws","depthClears"])&&app.outcome==="incomplete","partial application shape");
  req(app.eglError===12288&&app.glError===0&&app.eglMajor===1&&app.eglMinor===4&&app.clientVersion===3,"observed EGL versions and errors");
  req(app.emptyStatus===36055&&app.incompleteClearError===0,"observed incomplete FBO error mismatch");
  req(eq(app.trace,["identity","config_verified","current_verified","empty_fbo_incomplete"]),"observed stop boundary");
  req(empty(app.draws)&&app.solidDraws===0&&app.sampleDraws===0&&app.depthClears===0,"no draw evidence");
  return {archivedRecordsChecked:1,run:r.run,eglVersion:"1.4",clientVersion:3,emptyFramebufferStatus:36055,expectedClearError:1286,observedClearError:0,incompleteStatusObserved:true,incompleteClearRejectionVerified:false,rootCauseEstablished:false,depthAttachmentTested:false,depthOcclusionVerified:false,renderToTextureVerified:false,drawObservations:0,exactPixelObservations:0,observedEvents:4,cleanupCompletionVerified:false,nativeArm64RuntimeVerified:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkEglDepthPartialArchiveNegatives(r){
  const cases=[
    ["archive identity",x=>x.job=0],["archive identity",x=>x.aggregate.sourceRevision="wrong"],["archive identity",x=>x.aggregate.run="0"],
    ...["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified","physicalPhonePairVerified","nativeArm64Verified","vulkanPresentationVerified","physicalDisplayVerified","screenshotsRetained","physicalGpuVerified","gameRendererTested","rawPixelsRetained"].map(k=>["scope",x=>x.aggregate[k]=true]),
    ...["syntheticApkBuilt","syntheticApkInstalled","appResultObserved"].map(k=>["no partial promotion",x=>x.aggregate[k]=false]),
    ...["incompleteFramebufferRejected","depthOcclusionVerified","depthOnlyClearVerified","renderToTextureVerified","probeCompleted"].map(k=>["no partial promotion",x=>x.aggregate[k]=true]),
    ["no partial promotion",x=>x.aggregate.instrumentationResultCode=-1],["no partial promotion",x=>delete x.aggregate.failureStage],["no partial promotion",x=>x.aggregate.outcome="egl_depth_occlusion_clear_and_render_to_texture_verified"],
    ["runtime identity",x=>x.aggregate.runtimeDiagnostic.launcherElfMachine=183],["runtime identity",x=>x.aggregate.accelerationUsable=false],
    ["depth self-test",x=>x.oracleSelfTest.negativeControlsRejected=136],
    ...["oracleSelfTestPassed","incompleteFboRejectionRequired","depthDisabledControlRequired","depthOcclusionRequired","depthOnlyClearPreservationRequired","separateTargetSamplingRequired","exactSpatialDigestsRequired","partialNotPromoted"].map(k=>["depth self-test",x=>x.oracleSelfTest[k]=false]),
    ["inventory self-test",x=>x.inventorySelfTest.missingOrAmbiguousDataRejected=false],
    ["SDK admission policy",x=>x.aggregate.publicSdkInventory.previousBundledInstallRepeated=true],
    ["existing SDK packages",x=>x.aggregate.publicSdkInventory.packages["platforms;android-35"].install={attempted:true}],
    ["system image admission",x=>x.aggregate.publicSdkInventory.finalInventory["system-images;android-35;google_apis;x86_64"].initialDataLayout="raw"],
    ["guest identity",x=>x.aggregate.guestIdentity.kernel="aarch64"],
    ...Object.keys(r.aggregate.application).map(k=>["partial application shape",x=>delete x.aggregate.application[k]]),
    ["partial application shape",x=>x.aggregate.application.outcome="pass"],["partial application shape",x=>x.aggregate.application.completeStatus=36053],["partial application shape",x=>x.aggregate.application.depthBits=16],["partial application shape",x=>x.aggregate.application.rawPixels=[]],
    ...["eglError","glError","eglMajor","eglMinor","clientVersion"].map(k=>["observed EGL versions and errors",x=>x.aggregate.application[k]++]),
    ["observed incomplete FBO error mismatch",x=>x.aggregate.application.emptyStatus=36053],
    ["observed incomplete FBO error mismatch",x=>x.aggregate.application.incompleteClearError=1286],
    ["observed incomplete FBO error mismatch",x=>x.aggregate.application.incompleteClearError=1282],
    ...Array.from({length:4},(_,i)=>["observed stop boundary",x=>x.aggregate.application.trace.splice(i,1)]),
    ...Array.from({length:3},(_,i)=>["observed stop boundary",x=>{const t=x.aggregate.application.trace;[t[i],t[i+1]]=[t[i+1],t[i]]}]),
    ["observed stop boundary",x=>x.aggregate.application.trace.push("incomplete_clear_rejected")],
    ["observed stop boundary",x=>x.aggregate.application.trace.push("attachments_verified")],
    ["no draw evidence",x=>x.aggregate.application.draws.push({label:"control",spatialMatches:1024})],
    ...["solidDraws","sampleDraws","depthClears"].map(k=>["no draw evidence",x=>x.aggregate.application[k]++])
  ];
  let rejected=0;
  for(const [why,mutate] of cases){
    const copy=JSON.parse(JSON.stringify(r));mutate(copy);let err;
    try{verifyEglDepthPartialArchive(copy)}catch(e){err=e}
    if(err?.message!=="EGL DEPTH PARTIAL: "+why)throw Error("EGL DEPTH PARTIAL mutation did not reject: "+why+" / "+err?.message);
    rejected++;
  }
  return rejected;
}

const eglDepthPartialRecord=JSON.parse(readFileSync(new URL("./evidence/47600879687.json",import.meta.url),"utf8"));
const eglDepthPartialArchive=verifyEglDepthPartialArchive(eglDepthPartialRecord);
const eglDepthPartialNegatives=checkEglDepthPartialArchiveNegatives(eglDepthPartialRecord);
// Batch 35: preserve positive complete-target results without promoting the failed Batch 34 negative criterion.
function verifyEglDepthCompleteArchive(r){
  const req=(ok,why)=>{if(!ok)throw Error("EGL DEPTH COMPLETE: "+why)};
  const a=r?.aggregate,t=r?.oracleSelfTest,s=r?.inventorySelfTest;
  const eq=(x,y)=>JSON.stringify(x)===JSON.stringify(y);
  const keys=(v,ks)=>v&&typeof v==="object"&&!Array.isArray(v)&&eq(Object.keys(v).sort(),[...ks].sort());
  const all=(v,ks,value)=>ks.every(k=>v?.[k]===value);
  req(r?.run===47602464758&&r.job===145933556259&&r.sourceRevision==="214aab0bf7d7173802075d1721baa6de9b9f3e97"&&a?.run===String(r.run)&&a.sourceRevision===r.sourceRevision&&a.schema===1&&a.evidenceKind==="owned_single_x86_64_app_egl_complete_depth_texture","archive identity");
  req(all(a,["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified","physicalPhonePairVerified","nativeArm64Verified","vulkanPresentationVerified","physicalDisplayVerified","screenshotsRetained","physicalGpuVerified","gameRendererTested","rawPixelsRetained"],false),"scope");
  req(a.incompleteFramebufferRejected===false&&a.incompleteClearErrorTested===false,"failed negative criterion not promoted");
  req(all(a,["syntheticApkBuilt","syntheticApkInstalled","completeTargetGuardsVerified","depthOcclusionVerified","depthOnlyClearVerified","renderToTextureVerified","appResultObserved","probeCompleted"],true)&&a.instrumentationResultCode===-1&&a.failureStage===undefined&&a.outcome==="egl_complete_target_depth_clear_and_render_to_texture_verified","result summary");
  req(a.emulatorVersion==="37.3.10"&&a.accelerationUsable===true&&a.emulatorProvisionExitCode===0&&a.runtimeDiagnostic?.sdkLauncherSelected===true&&a.runtimeDiagnostic?.launcherElfMachine===62&&a.runtimeDiagnostic?.sdkPackageVersion===a.emulatorVersion&&a.runtimeDiagnostic?.runtimeBannerVersion===a.emulatorVersion&&a.runtimeDiagnostic?.versionExitCode===0&&all(a.libpulseRepair,["attempted","installAttempted","verified"],true)&&a.runtimeDiagnostic?.libpulseCheck?.before?.status==="missing"&&a.runtimeDiagnostic?.libpulseCheck?.after?.status==="resolved","runtime identity");
  req(t?.negativeControlsRejected===226&&all(t,["oracleSelfTestPassed","allRenderOperationsGuarded","incompleteClearErrorNotTested","depthDisabledControlRequired","depthOcclusionRequired","depthOnlyClearPreservationRequired","separateTargetSamplingRequired","exactSpatialDigestsRequired","partialNotPromoted"],true),"depth complete self-test");
  req(all(s,["inventoryOraclePassed","noBundledRetry","incompletePackageRejected","missingPackageFailureStops","initialDataLayoutOraclePassed","missingOrAmbiguousDataRejected"],true)&&s.rawSdkOutputRetained===false,"inventory self-test");
  const platform="platforms;android-35",tools="build-tools;35.0.0",image="system-images;android-35;google_apis;x86_64",inv=a.publicSdkInventory,p=inv?.packages,fin=inv?.finalInventory;
  const empty=v=>Array.isArray(v)&&v.length===0;
  const present=(v,rev,jar,layout)=>v?.state==="present"&&v.metadataMatches===true&&eq(v.revision,rev)&&empty(v.missingRequiredFiles)&&empty(v.nonExecutableTools)&&v.platformJarReadable===jar&&v.initialDataLayout===layout;
  req(inv?.policy==="inventory_first_verified_initial_data_layout_no_retry"&&inv.previousBundledInstallRepeated===false&&inv.availableGiBAtStart===87&&inv.outcome==="existing_and_individually_verified_packages"&&a.publicSdkInstallExitCode===undefined&&keys(p,[platform,tools,image])&&keys(fin,[platform,tools,image]),"SDK admission policy");
  req(p[platform].install===null&&p[platform].after===null&&present(p[platform].before,[2,0,0],true,null)&&present(fin[platform],[2,0,0],true,null)&&p[tools].install===null&&p[tools].after===null&&present(p[tools].before,[35,0,0],null,null)&&present(fin[tools],[35,0,0],null,null),"existing SDK packages");
  const x=p[image];
  req(x.before?.state==="absent"&&x.before.metadataMatches===false&&x.before.revision===null&&x.before.initialDataLayout===null&&x.install?.attempted===true&&x.install.exitCode===0&&empty(x.install.categories)&&present(x.after,[9,0,0],null,"official_empty_data_marker")&&present(fin[image],[9,0,0],null,"official_empty_data_marker"),"system image admission");
  req(a.guestIdentity?.abi==="x86_64"&&a.guestIdentity.kernel==="x86_64"&&a.guestIdentity.api===35&&a.guestIdentity.bootRuntimeMatches===true,"guest identity");
  const app=a.application;
  req(keys(app,["eglError","glError","eglMajor","eglMinor","clientVersion","emptyStatus","depthBits","completeStatus","framebufferDepthBits","detachedStatus","outcome","trace","draws","guards","solidDraws","sampleDraws","depthClears"])&&app.outcome==="pass","application shape");
  req(app.eglError===12288&&app.glError===0&&app.eglMajor===1&&app.eglMinor===4&&app.clientVersion===3,"observed EGL versions and errors");
  req(app.emptyStatus===36055&&app.completeStatus===36053&&app.detachedStatus===36055&&app.depthBits===16&&app.framebufferDepthBits===16,"attachment states and depth size");
  req(app.solidDraws===5&&app.sampleDraws===2&&app.depthClears===3,"draw and depth clear counts");
  const trace=["identity","config_verified","current_verified","empty_fbo_incomplete","empty_target_not_rendered","attachments_verified","programs_ready","depth_disabled_control","draw_control","depth_enabled","draw_depth","sample_default","draw_sample","depth_clear_only","draw_preserved","draw_far_after_clear","draw_blue","sample_default_again","draw_sample_blue","attachments_detached","empty_fbo_again","objects_deleted","unbound","surface_destroyed","context_destroyed","display_terminated","thread_released","no_current"];
  req(eq(app.trace,trace),"observed render and retirement order");
  const guardOps=[["clear_control","offscreen"],["control_near","offscreen"],["control_far","offscreen"],["read_control","offscreen"],["clear_depth","offscreen"],["depth_near","offscreen"],["depth_far","offscreen"],["read_depth","offscreen"],["clear_sample","default"],["sample_sample","default"],["read_sample","default"],["clear_depth_only","offscreen"],["read_preserved","offscreen"],["blue_far","offscreen"],["read_blue","offscreen"],["clear_sample_blue","default"],["sample_sample_blue","default"],["read_sample_blue","default"]];
  req(Array.isArray(app.guards)&&app.guards.length===18,"guard inventory");
  for(let i=0;i<18;i++){const g=app.guards[i],[operation,target]=guardOps[i];req(keys(g,["operation","target","complete"])&&g.operation===operation&&g.target===target&&g.complete===true,"observed complete target guard");}
  req(Array.isArray(app.draws)&&app.draws.length===6,"draw inventory");
  const phases=[["control",1],["depth",2],["sample",2],["preserved",2],["blue",3],["sample_blue",3]];
  const colors=[[0,1024,0],[512,512,0],[0,0,1024]];
  const hashes=["56419a079049271b37eea3515c12bbafb46578e6ac4db012c61395ef8b2e5a68","531b42afea4ea2a6c8dac4c2bcb69b70d38b405f2256530effad6a4deb9991b9","590d140f13d7c4fac61d0745e2ece4e5afc4ce50af80f4a8470f5fcf00495101"];
  let pixels=0;
  for(let i=0;i<6;i++){const d=app.draws[i],[label,pattern]=phases[i];req(keys(d,["label","pattern","red","green","blue","other","spatialMatches","sha256"])&&d.label===label&&d.pattern===pattern,"draw phase identity");req(eq([d.red,d.green,d.blue],colors[pattern-1])&&d.other===0&&d.spatialMatches===1024&&d.sha256===hashes[pattern-1],"exact spatial readback");pixels+=d.spatialMatches;}
  req(pixels===6144,"pixel accounting");
  return {archivedRecordsChecked:1,run:r.run,eglVersion:"1.4",clientVersion:3,depthBits:16,framebufferDepthBits:16,emptyStatus:36055,completeStatus:36053,detachedStatus:36055,guardedOperations:18,offscreenGuards:12,defaultGuards:6,solidDraws:5,sampleDraws:2,depthClears:3,readbacks:6,exactPixelObservations:pixels,distinctDigests:3,otherPixels:0,observedEvents:28,incompleteClearErrorTested:false,incompleteFramebufferRejected:false,priorBatch34FailureResolved:false,physicalGpuVerified:false,gameRendererTested:false,nativeArm64RuntimeVerified:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkEglDepthCompleteArchiveNegatives(r){
  const cases=[
    ["archive identity",x=>x.job=0],["archive identity",x=>x.aggregate.sourceRevision="wrong"],["archive identity",x=>x.aggregate.run="0"],
    ...["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified","physicalPhonePairVerified","nativeArm64Verified","vulkanPresentationVerified","physicalDisplayVerified","screenshotsRetained","physicalGpuVerified","gameRendererTested","rawPixelsRetained"].map(k=>["scope",x=>x.aggregate[k]=true]),
    ...["incompleteFramebufferRejected","incompleteClearErrorTested"].map(k=>["failed negative criterion not promoted",x=>x.aggregate[k]=true]),
    ...["syntheticApkBuilt","syntheticApkInstalled","completeTargetGuardsVerified","depthOcclusionVerified","depthOnlyClearVerified","renderToTextureVerified","appResultObserved","probeCompleted"].map(k=>["result summary",x=>x.aggregate[k]=false]),
    ["result summary",x=>x.aggregate.instrumentationResultCode=0],["result summary",x=>x.aggregate.failureStage="egl_depth_complete"],
    ["runtime identity",x=>x.aggregate.runtimeDiagnostic.launcherElfMachine=183],["runtime identity",x=>x.aggregate.accelerationUsable=false],
    ["depth complete self-test",x=>x.oracleSelfTest.negativeControlsRejected=225],
    ...["oracleSelfTestPassed","allRenderOperationsGuarded","incompleteClearErrorNotTested","depthDisabledControlRequired","depthOcclusionRequired","depthOnlyClearPreservationRequired","separateTargetSamplingRequired","exactSpatialDigestsRequired","partialNotPromoted"].map(k=>["depth complete self-test",x=>x.oracleSelfTest[k]=false]),
    ["inventory self-test",x=>x.inventorySelfTest.missingOrAmbiguousDataRejected=false],
    ["SDK admission policy",x=>x.aggregate.publicSdkInventory.previousBundledInstallRepeated=true],
    ["existing SDK packages",x=>x.aggregate.publicSdkInventory.packages["platforms;android-35"].install={attempted:true}],
    ["system image admission",x=>x.aggregate.publicSdkInventory.finalInventory["system-images;android-35;google_apis;x86_64"].initialDataLayout="raw"],
    ["guest identity",x=>x.aggregate.guestIdentity.kernel="aarch64"],
    ...Object.keys(r.aggregate.application).map(k=>["application shape",x=>delete x.aggregate.application[k]]),
    ["application shape",x=>x.aggregate.application.outcome="incomplete"],["application shape",x=>x.aggregate.application.incompleteClearError=1286],["application shape",x=>x.aggregate.application.rawPixels=[]],
    ...["eglError","glError","eglMajor","eglMinor","clientVersion"].map(k=>["observed EGL versions and errors",x=>x.aggregate.application[k]++]),
    ...["emptyStatus","completeStatus","detachedStatus","depthBits","framebufferDepthBits"].map(k=>["attachment states and depth size",x=>x.aggregate.application[k]++]),
    ...["solidDraws","sampleDraws","depthClears"].map(k=>["draw and depth clear counts",x=>x.aggregate.application[k]--]),
    ...Array.from({length:28},(_,i)=>["observed render and retirement order",x=>x.aggregate.application.trace.splice(i,1)]),
    ...Array.from({length:27},(_,i)=>["observed render and retirement order",x=>{const t=x.aggregate.application.trace;[t[i],t[i+1]]=[t[i+1],t[i]]}]),
    ["observed render and retirement order",x=>x.aggregate.application.trace[4]="incomplete_clear_rejected"],
    ["guard inventory",x=>x.aggregate.application.guards.push(x.aggregate.application.guards[0])],
    ["draw inventory",x=>x.aggregate.application.draws.pop()],
    ["draw inventory",x=>x.aggregate.application.draws.push(x.aggregate.application.draws[0])],
    ["draw phase identity",x=>x.aggregate.application.draws.reverse()]
  ];
  for(let i=0;i<18;i++){
    cases.push(["guard inventory",x=>x.aggregate.application.guards.splice(i,1)]);
    for(const k of ["operation","target","complete"])cases.push(["observed complete target guard",x=>{const g=x.aggregate.application.guards[i];g[k]=k==="operation"?"wrong":k==="target"?(g.target==="default"?"offscreen":"default"):false}]);
    cases.push(["observed complete target guard",x=>x.aggregate.application.guards[i].handle=123]);
    if(i<17)cases.push(["observed complete target guard",x=>{const g=x.aggregate.application.guards;[g[i],g[i+1]]=[g[i+1],g[i]]}]);
  }
  for(let i=0;i<6;i++){
    cases.push(["draw phase identity",x=>x.aggregate.application.draws[i].label="wrong"],["draw phase identity",x=>x.aggregate.application.draws[i].pattern=0],["draw phase identity",x=>x.aggregate.application.draws[i].raw=[]]);
    for(const k of ["red","green","blue","other","spatialMatches"])cases.push(["exact spatial readback",x=>x.aggregate.application.draws[i][k]++]);
    cases.push(["exact spatial readback",x=>x.aggregate.application.draws[i].sha256="0".repeat(64)]);
  }
  let rejected=0;
  for(const [why,mutate] of cases){const copy=JSON.parse(JSON.stringify(r));mutate(copy);let err;try{verifyEglDepthCompleteArchive(copy)}catch(e){err=e}if(err?.message!=="EGL DEPTH COMPLETE: "+why)throw Error("mutation did not reject: "+why+" / "+err?.message);rejected++;}
  return rejected;
}

const eglDepthCompleteRecord=JSON.parse(readFileSync(new URL("./evidence/47602464758.json",import.meta.url),"utf8"));
const eglDepthCompleteArchive=verifyEglDepthCompleteArchive(eglDepthCompleteRecord);
const eglDepthCompleteNegatives=checkEglDepthCompleteArchiveNegatives(eglDepthCompleteRecord);
// Batch 36: preserve synchronous bounded direct buffer mutation and rejection evidence.
function verifyJniBufferArchive(r){
  const req=(ok,why)=>{if(!ok)throw Error("JNI BUFFER: "+why)};
  const a=r?.aggregate,t=r?.oracleSelfTest,s=r?.inventorySelfTest;
  const eq=(x,y)=>JSON.stringify(x)===JSON.stringify(y);
  const keys=(v,ks)=>v&&typeof v==="object"&&!Array.isArray(v)&&eq(Object.keys(v).sort(),[...ks].sort());
  const all=(v,ks,value)=>ks.every(k=>v?.[k]===value);
  req(r?.run===47604237742&&r.job===145939100458&&r.sourceRevision==="ae8da22e422467bf2314a3fbdda2adbdf2c09f98"&&a?.run===String(r.run)&&a.sourceRevision===r.sourceRevision&&a.schema===1&&a.evidenceKind==="owned_single_x86_64_app_jni_direct_buffer","archive identity");
  req(all(a,["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified","physicalPhonePairVerified","nativeArm64Verified","vulkanPresentationVerified","physicalDisplayVerified","screenshotsRetained","concurrentBufferAccessVerified","zeroCopyPerformanceVerified","postReturnPointerLifetimeVerified","gameNativeBuffersTested","rawAddressesRetained","rawPayloadRetained"],false),"scope");
  req(all(a,["syntheticApkBuilt","syntheticApkInstalled","jniDirectSliceWriteVerified","jniBufferRejectionVerified","jniOwnerPreservationVerified","appResultObserved","probeCompleted"],true)&&a.instrumentationResultCode===-1&&a.failureStage===undefined&&a.outcome==="jni_direct_slice_bounds_mutation_and_rejection_verified","result summary");
  req(a.emulatorVersion==="37.3.10"&&a.accelerationUsable===true&&a.emulatorProvisionExitCode===0&&a.runtimeDiagnostic?.sdkLauncherSelected===true&&a.runtimeDiagnostic?.launcherElfMachine===62&&a.runtimeDiagnostic?.sdkPackageVersion===a.emulatorVersion&&a.runtimeDiagnostic?.runtimeBannerVersion===a.emulatorVersion&&a.runtimeDiagnostic?.versionExitCode===0&&all(a.libpulseRepair,["attempted","installAttempted","verified"],true)&&a.runtimeDiagnostic?.libpulseCheck?.before?.status==="missing"&&a.runtimeDiagnostic?.libpulseCheck?.after?.status==="resolved","runtime identity");
  req(t?.negativeControlsRejected===177&&all(t,["oracleSelfTestPassed","nonDirectCapacityReadOnlyRejectionsRequired","twoBoundedSliceWritesRequired","wholeOwnerAndHeapPreservationRequired","fourNativeChecksumsRequired","javaStateRetentionRequired","partialNotPromoted"],true),"buffer self-test");
  req(all(s,["inventoryOraclePassed","noBundledRetry","incompletePackageRejected","missingPackageFailureStops","initialDataLayoutOraclePassed","missingOrAmbiguousDataRejected"],true)&&s.rawSdkOutputRetained===false,"inventory self-test");
  const platform="platforms;android-35",tools="build-tools;35.0.0",image="system-images;android-35;google_apis;x86_64",inv=a.publicSdkInventory,p=inv?.packages,fin=inv?.finalInventory;
  const empty=v=>Array.isArray(v)&&v.length===0;
  const present=(v,rev,jar,layout)=>v?.state==="present"&&v.metadataMatches===true&&eq(v.revision,rev)&&empty(v.missingRequiredFiles)&&empty(v.nonExecutableTools)&&v.platformJarReadable===jar&&v.initialDataLayout===layout;
  req(inv?.policy==="inventory_first_verified_initial_data_layout_no_retry"&&inv.previousBundledInstallRepeated===false&&inv.availableGiBAtStart===83&&inv.outcome==="existing_and_individually_verified_packages"&&a.publicSdkInstallExitCode===undefined&&keys(p,[platform,tools,image])&&keys(fin,[platform,tools,image]),"SDK admission policy");
  req(p[platform].install===null&&p[platform].after===null&&present(p[platform].before,[2,0,0],true,null)&&present(fin[platform],[2,0,0],true,null)&&p[tools].install===null&&p[tools].after===null&&present(p[tools].before,[35,0,0],null,null)&&present(fin[tools],[35,0,0],null,null),"existing SDK packages");
  const x=p[image];
  req(x.before?.state==="absent"&&x.before.metadataMatches===false&&x.before.revision===null&&x.before.initialDataLayout===null&&x.install?.attempted===true&&x.install.exitCode===0&&empty(x.install.categories)&&present(x.after,[9,0,0],null,"official_empty_data_marker")&&present(fin[image],[9,0,0],null,"official_empty_data_marker"),"system image admission");
  const ndk=a.ndkInventory;
  req(ndk?.before?.state==="absent"&&ndk.before.revisionMatches===false&&ndk.before.compilerExecutable===false&&ndk.install?.attempted===true&&ndk.install.exitCode===0&&empty(ndk.install.categories)&&ndk.after?.state==="present"&&ndk.after.revisionMatches===true&&ndk.after.compilerExecutable===true,"NDK admission");
  const pkg=a.packageIdentity;
  req(keys(pkg,["elfMachine","elfClassBits","elfType","nativeLibraryEntries","librarySha256","apkSha256"])&&pkg.elfMachine===62&&pkg.elfClassBits===64&&pkg.elfType===3&&pkg.nativeLibraryEntries===1&&pkg.librarySha256==="18b5f6c5f85539ba48466e36f2ffbf1486c0438c59cb2db878217fafc3fecc0e"&&pkg.apkSha256==="bce46fb3db563718283a36cd127c913a859adb08a01ceeccd231336bbce902b5","signed package identity");
  req(a.guestIdentity?.abi==="x86_64"&&a.guestIdentity.kernel==="x86_64"&&a.guestIdentity.api===35&&a.guestIdentity.bootRuntimeMatches===true,"guest identity");
  const app=a.application;
  req(keys(app,["outcome","identityVerified","libraryLoaded","phases","trace"])&&app.outcome==="pass"&&app.identityVerified===true&&app.libraryLoaded===true,"application shape");
  req(eq(app.trace,["identity","library_loaded","owner_initialized","heap_checked","short_checked","readonly_checked","first_checked","second_checked","complete"]),"observed JNI order");
  req(Array.isArray(app.phases)&&app.phases.length===5,"phase inventory");
  const expected=[["heap",-1,0,0,1,0,0,0,0,257],["short",256,1,0,2,0,0,0,0,0],["readonly",257,1,1,3,0,0,0,0,0],["first",257,1,0,4,257,257,2056518829,2160877356,0],["second",257,1,0,4,257,257,3049276476,2537466166,0]];
  const checksum=(g,changed)=>{let h=2166136261;for(let i=0;i<257;i++){let b=(g*71+i*13+Math.floor(i/17)*29)&255;if(changed)b^=(g*43+i*7)&255;h=Math.imul(h^b,16777619)>>>0;}return h;};
  let javaComparisons=0,nativeMatches=0,nativeWrites=0,rejections=0;
  for(let i=0;i<5;i++){
    const p=app.phases[i],[phase,capacity,addressPresent,readOnly,status,readMatches,written,hashBefore,hashAfter,heapMatches]=expected[i];
    req(keys(p,["phase","native","ownerMatches","heapMatches","javaStateVerified"])&&p.phase===phase,"phase identity");
    const v=p.native;
    req(keys(v,["machine","pointerBytes","uidMatches","pidMatches","capacity","addressPresent","readOnly","status","readMatches","written","hashBefore","hashAfter"])&&v.machine===62&&v.pointerBytes===8&&v.uidMatches===1&&v.pidMatches===1,"native identity and shape");
    req(v.capacity===capacity&&v.addressPresent===addressPresent&&v.readOnly===readOnly&&v.status===status,"observed admission decision");
    req(v.readMatches===readMatches&&v.written===written&&v.hashBefore===hashBefore&&v.hashAfter===hashAfter,"bounded native mutation and checksums");
    if(i>=3)req(v.hashBefore===checksum(i-2,false)&&v.hashAfter===checksum(i-2,true),"independent native checksums");
    else rejections++;
    req(p.ownerMatches===1024&&p.heapMatches===heapMatches&&p.javaStateVerified===true,"owner and Java state preservation");
    javaComparisons+=p.ownerMatches+p.heapMatches;nativeMatches+=v.readMatches;nativeWrites+=v.written;
  }
  req(javaComparisons===5377&&nativeMatches===514&&nativeWrites===514&&rejections===3,"byte accounting");
  return {archivedRecordsChecked:1,run:r.run,elfMachine:62,ownerCapacity:1024,sliceCapacity:257,phases:5,rejectionsBeforeAccess:3,positiveSliceMutations:2,javaByteComparisons:javaComparisons,nativeInputMatches:nativeMatches,nativeWrites:nativeWrites,independentNativeChecksums:4,javaStateVerified:true,observedEvents:9,concurrentBufferAccessVerified:false,zeroCopyPerformanceVerified:false,postReturnPointerLifetimeVerified:false,gameNativeBuffersTested:false,nativeArm64RuntimeVerified:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkJniBufferArchiveNegatives(r){
  const cases=[
    ["archive identity",x=>x.job=0],["archive identity",x=>x.aggregate.sourceRevision="wrong"],["archive identity",x=>x.aggregate.run="0"],
    ...["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified","physicalPhonePairVerified","nativeArm64Verified","vulkanPresentationVerified","physicalDisplayVerified","screenshotsRetained","concurrentBufferAccessVerified","zeroCopyPerformanceVerified","postReturnPointerLifetimeVerified","gameNativeBuffersTested","rawAddressesRetained","rawPayloadRetained"].map(k=>["scope",x=>x.aggregate[k]=true]),
    ...["syntheticApkBuilt","syntheticApkInstalled","jniDirectSliceWriteVerified","jniBufferRejectionVerified","jniOwnerPreservationVerified","appResultObserved","probeCompleted"].map(k=>["result summary",x=>x.aggregate[k]=false]),
    ["result summary",x=>x.aggregate.instrumentationResultCode=0],["result summary",x=>x.aggregate.failureStage="jni_buffer"],
    ["runtime identity",x=>x.aggregate.runtimeDiagnostic.launcherElfMachine=183],["runtime identity",x=>x.aggregate.accelerationUsable=false],
    ["buffer self-test",x=>x.oracleSelfTest.negativeControlsRejected=176],
    ...["oracleSelfTestPassed","nonDirectCapacityReadOnlyRejectionsRequired","twoBoundedSliceWritesRequired","wholeOwnerAndHeapPreservationRequired","fourNativeChecksumsRequired","javaStateRetentionRequired","partialNotPromoted"].map(k=>["buffer self-test",x=>x.oracleSelfTest[k]=false]),
    ["inventory self-test",x=>x.inventorySelfTest.missingOrAmbiguousDataRejected=false],
    ["SDK admission policy",x=>x.aggregate.publicSdkInventory.previousBundledInstallRepeated=true],
    ["existing SDK packages",x=>x.aggregate.publicSdkInventory.packages["platforms;android-35"].install={attempted:true}],
    ["system image admission",x=>x.aggregate.publicSdkInventory.finalInventory["system-images;android-35;google_apis;x86_64"].initialDataLayout="raw"],
    ["NDK admission",x=>x.aggregate.ndkInventory.install.exitCode=1],["NDK admission",x=>x.aggregate.ndkInventory.after.compilerExecutable=false],
    ...["elfMachine","elfClassBits","elfType","nativeLibraryEntries"].map(k=>["signed package identity",x=>x.aggregate.packageIdentity[k]++]),
    ["signed package identity",x=>x.aggregate.packageIdentity.librarySha256="0".repeat(64)],["signed package identity",x=>x.aggregate.packageIdentity.apkSha256="0".repeat(64)],
    ["guest identity",x=>x.aggregate.guestIdentity.kernel="aarch64"],
    ...Object.keys(r.aggregate.application).map(k=>["application shape",x=>delete x.aggregate.application[k]]),
    ["application shape",x=>x.aggregate.application.outcome="incomplete"],["application shape",x=>x.aggregate.application.raw=[]],
    ["application shape",x=>x.aggregate.application.identityVerified=false],["application shape",x=>x.aggregate.application.libraryLoaded=false],
    ...Array.from({length:9},(_,i)=>["observed JNI order",x=>x.aggregate.application.trace.splice(i,1)]),
    ...Array.from({length:8},(_,i)=>["observed JNI order",x=>{const t=x.aggregate.application.trace;[t[i],t[i+1]]=[t[i+1],t[i]]}]),
    ["phase inventory",x=>x.aggregate.application.phases.push(x.aggregate.application.phases[0])],
  ];
  for(let i=0;i<5;i++){
    cases.push(["phase inventory",x=>x.aggregate.application.phases.splice(i,1)]);
    cases.push(["phase identity",x=>x.aggregate.application.phases[i].phase="wrong"],["phase identity",x=>x.aggregate.application.phases[i].raw=[]]);
    for(const k of Object.keys(r.aggregate.application.phases[i].native))cases.push(["native identity and shape",x=>delete x.aggregate.application.phases[i].native[k]]);
    cases.push(["native identity and shape",x=>x.aggregate.application.phases[i].native.rawAddress=123]);
    for(const k of ["machine","pointerBytes","uidMatches","pidMatches"])cases.push(["native identity and shape",x=>x.aggregate.application.phases[i].native[k]++]);
    for(const k of ["capacity","addressPresent","readOnly","status"])cases.push(["observed admission decision",x=>x.aggregate.application.phases[i].native[k]++]);
    for(const k of ["readMatches","written","hashBefore","hashAfter"])cases.push(["bounded native mutation and checksums",x=>x.aggregate.application.phases[i].native[k]++]);
    for(const k of ["ownerMatches","heapMatches"])cases.push(["owner and Java state preservation",x=>x.aggregate.application.phases[i][k]--]);
    cases.push(["owner and Java state preservation",x=>x.aggregate.application.phases[i].javaStateVerified=false]);
    if(i<4)cases.push(["phase identity",x=>{const p=x.aggregate.application.phases;[p[i],p[i+1]]=[p[i+1],p[i]]}]);
  }
  let rejected=0;
  for(const [why,mutate] of cases){const copy=JSON.parse(JSON.stringify(r));mutate(copy);let err;try{verifyJniBufferArchive(copy)}catch(e){err=e}if(err?.message!=="JNI BUFFER: "+why)throw Error("mutation did not reject: "+why+" / "+err?.message);rejected++;}
  return rejected;
}

const jniBufferRecord=JSON.parse(readFileSync(new URL("./evidence/47604237742.json",import.meta.url),"utf8"));
const jniBufferArchive=verifyJniBufferArchive(jniBufferRecord);
const jniBufferNegatives=checkJniBufferArchiveNegatives(jniBufferRecord);
// Batch 37: preserve actual remote Binder death and maintained-binding recovery; the archived callback order is not a universal ordering contract.
function verifyBinderReconnectArchive(r){
  const req=(ok,why)=>{if(!ok)throw Error("BINDER RECONNECT: "+why)};
  const a=r?.aggregate,t=r?.oracleSelfTest,s=r?.inventorySelfTest;
  const eq=(x,y)=>JSON.stringify(x)===JSON.stringify(y);
  const keys=(v,ks)=>v&&typeof v==="object"&&!Array.isArray(v)&&eq(Object.keys(v).sort(),[...ks].sort());
  const all=(v,ks,value)=>ks.every(k=>v?.[k]===value);
  req(r?.run===47605874886&&r.job===145944218364&&r.sourceRevision==="8ab1421563ab52a0f760ef6771b2723492773631"&&a?.run===String(r.run)&&a.sourceRevision===r.sourceRevision&&a.schema===1&&a.evidenceKind==="owned_single_x86_64_app_remote_binder_reconnect","archive identity");
  req(all(a,["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified","physicalPhonePairVerified","nativeArm64Verified","vulkanPresentationVerified","physicalDisplayVerified","screenshotsRetained","independentHostProcessExitVerified","naturalFailureRecoveryVerified","forcedStopUsed","gameServiceTested","rawProcessIdsRetained"],false),"scope");
  req(all(a,["syntheticApkBuilt","syntheticApkInstalled","remoteBinderDeathVerified","frameworkDisconnectVerified","automaticReconnectionVerified","freshRemoteServiceStateVerified","appResultObserved","probeCompleted"],true)&&a.instrumentationResultCode===-1&&a.failureStage===undefined&&a.outcome==="remote_binder_death_automatic_reconnection_fresh_state_verified","result summary");
  req(a.emulatorVersion==="37.3.10"&&a.accelerationUsable===true&&a.emulatorProvisionExitCode===0&&a.runtimeDiagnostic?.sdkLauncherSelected===true&&a.runtimeDiagnostic?.launcherElfMachine===62&&a.runtimeDiagnostic?.sdkPackageVersion===a.emulatorVersion&&a.runtimeDiagnostic?.runtimeBannerVersion===a.emulatorVersion&&a.runtimeDiagnostic?.versionExitCode===0&&all(a.libpulseRepair,["attempted","installAttempted","verified"],true)&&a.runtimeDiagnostic?.libpulseCheck?.before?.status==="missing"&&a.runtimeDiagnostic?.libpulseCheck?.after?.status==="resolved","runtime identity");
  req(t?.negativeControlsRejected===92&&all(t,["oracleSelfTestPassed","actualDeathAndDisconnectRequired","automaticReconnectionRequired","freshStateRequired","independentDeathCallbackOrderAccepted","partialNotPromoted"],true),"reconnect self-test");
  req(all(s,["inventoryOraclePassed","noBundledRetry","incompletePackageRejected","missingPackageFailureStops","initialDataLayoutOraclePassed","missingOrAmbiguousDataRejected"],true)&&s.rawSdkOutputRetained===false,"inventory self-test");
  const platform="platforms;android-35",tools="build-tools;35.0.0",image="system-images;android-35;google_apis;x86_64",inv=a.publicSdkInventory,p=inv?.packages,fin=inv?.finalInventory;
  const empty=v=>Array.isArray(v)&&v.length===0;
  const present=(v,rev,jar,layout)=>v?.state==="present"&&v.metadataMatches===true&&eq(v.revision,rev)&&empty(v.missingRequiredFiles)&&empty(v.nonExecutableTools)&&v.platformJarReadable===jar&&v.initialDataLayout===layout;
  req(inv?.policy==="inventory_first_verified_initial_data_layout_no_retry"&&inv.previousBundledInstallRepeated===false&&inv.availableGiBAtStart===83&&inv.outcome==="existing_and_individually_verified_packages"&&a.publicSdkInstallExitCode===undefined&&keys(p,[platform,tools,image])&&keys(fin,[platform,tools,image]),"SDK admission policy");
  req(p[platform].install===null&&p[platform].after===null&&present(p[platform].before,[2,0,0],true,null)&&present(fin[platform],[2,0,0],true,null)&&p[tools].install===null&&p[tools].after===null&&present(p[tools].before,[35,0,0],null,null)&&present(fin[tools],[35,0,0],null,null),"existing SDK packages");
  const x=p[image];
  req(x.before?.state==="absent"&&x.before.metadataMatches===false&&x.before.revision===null&&x.before.initialDataLayout===null&&x.install?.attempted===true&&x.install.exitCode===0&&empty(x.install.categories)&&present(x.after,[9,0,0],null,"official_empty_data_marker")&&present(fin[image],[9,0,0],null,"official_empty_data_marker"),"system image admission");
  req(a.guestIdentity?.abi==="x86_64"&&a.guestIdentity.kernel==="x86_64"&&a.guestIdentity.api===35&&a.guestIdentity.bootRuntimeMatches===true,"guest identity");
  const app=a.application,flags=["identityVerified","deathLinked","oldBinderDead","oldStateRetired","freshIdentity","clientRetained","cleanupVerified"],counts={binds:1,connections:2,disconnects:1,deaths:1,sends:3,unbinds:1,unexpected:0,activeGeneration:0,acceptedValue:0};
  req(keys(app,["outcome","trace","replies",...flags,...Object.keys(counts)])&&app.outcome==="pass","application shape");
  req(all(app,flags,true),"actual death and recovery flags");
  req(Object.entries(counts).every(([k,v])=>app[k]===v),"single maintained binding and cleanup counts");
  const trace=["identity","bind_returned","connected_a","open_sent","accepted_a","death_linked","terminate_sent","disconnected_a","death_a","connected_b","recovery_admitted","recover_sent","accepted_b","client_retained","unbind_returned","complete"];
  req(eq(app.trace,trace),"observed callback and recovery order");
  req(Array.isArray(app.replies)&&app.replies.length===2,"reply inventory");
  for(let i=0;i<2;i++){
    const v=app.replies[i],g=i+1;
    req(keys(v,["generation","nonce","serviceBefore","clientBefore","acceptedValue","sameUid","distinctFromClient","requestUidVerified","freshFromPrevious"])&&v.generation===g&&v.nonce===(i?2021:1011),"reply identity");
    req(v.serviceBefore===0&&v.clientBefore===0&&v.acceptedValue===g*111,"fresh service and client state");
    req(all(v,["sameUid","distinctFromClient","requestUidVerified"],true)&&v.freshFromPrevious===(i===1),"remote worker identity");
  }
  return {archivedRecordsChecked:1,run:r.run,binds:1,connections:2,disconnects:1,deathNotifications:1,sends:3,replies:2,unbinds:1,observedEvents:16,observedCallbackOrder:["disconnected_a","death_a","connected_b"],acceptedValues:[111,222],serviceInitialValues:[0,0],oldStateRetired:true,freshRemoteIdentity:true,originalClientRetained:true,unexpectedCallbacks:0,independentHostProcessExitVerified:false,naturalFailureRecoveryVerified:false,gameServiceTested:false,nativeArm64RuntimeVerified:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkBinderReconnectArchiveNegatives(r){
  const cases=[
    ["archive identity",x=>x.job=0],["archive identity",x=>x.aggregate.sourceRevision="wrong"],["archive identity",x=>x.aggregate.run="0"],
    ...["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified","physicalPhonePairVerified","nativeArm64Verified","vulkanPresentationVerified","physicalDisplayVerified","screenshotsRetained","independentHostProcessExitVerified","naturalFailureRecoveryVerified","forcedStopUsed","gameServiceTested","rawProcessIdsRetained"].map(k=>["scope",x=>x.aggregate[k]=true]),
    ...["syntheticApkBuilt","syntheticApkInstalled","remoteBinderDeathVerified","frameworkDisconnectVerified","automaticReconnectionVerified","freshRemoteServiceStateVerified","appResultObserved","probeCompleted"].map(k=>["result summary",x=>x.aggregate[k]=false]),
    ["result summary",x=>x.aggregate.instrumentationResultCode=0],["result summary",x=>x.aggregate.failureStage="binder_reconnect"],
    ["runtime identity",x=>x.aggregate.runtimeDiagnostic.launcherElfMachine=183],["runtime identity",x=>x.aggregate.accelerationUsable=false],
    ["reconnect self-test",x=>x.oracleSelfTest.negativeControlsRejected=91],
    ...["oracleSelfTestPassed","actualDeathAndDisconnectRequired","automaticReconnectionRequired","freshStateRequired","independentDeathCallbackOrderAccepted","partialNotPromoted"].map(k=>["reconnect self-test",x=>x.oracleSelfTest[k]=false]),
    ["inventory self-test",x=>x.inventorySelfTest.missingOrAmbiguousDataRejected=false],
    ["SDK admission policy",x=>x.aggregate.publicSdkInventory.previousBundledInstallRepeated=true],
    ["existing SDK packages",x=>x.aggregate.publicSdkInventory.packages["platforms;android-35"].install={attempted:true}],
    ["system image admission",x=>x.aggregate.publicSdkInventory.finalInventory["system-images;android-35;google_apis;x86_64"].initialDataLayout="raw"],
    ["guest identity",x=>x.aggregate.guestIdentity.kernel="aarch64"],
    ...Object.keys(r.aggregate.application).map(k=>["application shape",x=>delete x.aggregate.application[k]]),
    ["application shape",x=>x.aggregate.application.outcome="incomplete"],["application shape",x=>x.aggregate.application.workerPid=123],
    ...["identityVerified","deathLinked","oldBinderDead","oldStateRetired","freshIdentity","clientRetained","cleanupVerified"].map(k=>["actual death and recovery flags",x=>x.aggregate.application[k]=false]),
    ...["binds","connections","disconnects","deaths","sends","unbinds","unexpected","activeGeneration","acceptedValue"].map(k=>["single maintained binding and cleanup counts",x=>x.aggregate.application[k]++]),
    ...Array.from({length:16},(_,i)=>["observed callback and recovery order",x=>x.aggregate.application.trace.splice(i,1)]),
    ...Array.from({length:15},(_,i)=>["observed callback and recovery order",x=>{const t=x.aggregate.application.trace;[t[i],t[i+1]]=[t[i+1],t[i]]}]),
    ["observed callback and recovery order",x=>x.aggregate.application.trace.push("bind_returned")],
    ["reply inventory",x=>x.aggregate.application.replies.pop()],["reply inventory",x=>x.aggregate.application.replies.push(x.aggregate.application.replies[0])],
    ["reply identity",x=>x.aggregate.application.replies.reverse()]
  ];
  for(let i=0;i<2;i++){
    for(const k of Object.keys(r.aggregate.application.replies[i]))cases.push(["reply identity",x=>delete x.aggregate.application.replies[i][k]]);
    cases.push(["reply identity",x=>x.aggregate.application.replies[i].token="raw"]);
    for(const k of ["generation","nonce"])cases.push(["reply identity",x=>x.aggregate.application.replies[i][k]++]);
    for(const k of ["serviceBefore","clientBefore","acceptedValue"])cases.push(["fresh service and client state",x=>x.aggregate.application.replies[i][k]++]);
    for(const k of ["sameUid","distinctFromClient","requestUidVerified","freshFromPrevious"])cases.push(["remote worker identity",x=>x.aggregate.application.replies[i][k]=!x.aggregate.application.replies[i][k]]);
  }
  let rejected=0;
  for(const [why,mutate] of cases){const copy=JSON.parse(JSON.stringify(r));mutate(copy);let err;try{verifyBinderReconnectArchive(copy)}catch(e){err=e}if(err?.message!=="BINDER RECONNECT: "+why)throw Error("mutation did not reject: "+why+" / "+err?.message);rejected++;}
  return rejected;
}

const binderReconnectRecord=JSON.parse(readFileSync(new URL("./evidence/47605874886.json",import.meta.url),"utf8"));
const binderReconnectArchive=verifyBinderReconnectArchive(binderReconnectRecord);
const binderReconnectNegatives=checkBinderReconnectArchiveNegatives(binderReconnectRecord);
// Batch 38: preserve CPU plane layout, bidirectional same-process alias visibility, and ordered close/read evidence.
function verifyHardwareBufferArchive(r){
  const req=(ok,why)=>{if(!ok)throw Error("HARDWARE BUFFER: "+why)};
  const a=r?.aggregate,t=r?.oracleSelfTest,s=r?.inventorySelfTest;
  const eq=(x,y)=>JSON.stringify(x)===JSON.stringify(y);
  const keys=(v,ks)=>v&&typeof v==="object"&&!Array.isArray(v)&&eq(Object.keys(v).sort(),[...ks].sort());
  const all=(v,ks,value)=>ks.every(k=>v?.[k]===value);
  req(r?.run===47607538112&&r.job===145949480355&&r.sourceRevision==="0132fe513596cd76f80e9b37ff4246750c3de728"&&a?.run===String(r.run)&&a.sourceRevision===r.sourceRevision&&a.schema===1&&a.evidenceKind==="owned_single_x86_64_app_hardware_buffer_alias","archive identity");
  req(all(a,["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified","physicalPhonePairVerified","nativeArm64Verified","vulkanPresentationVerified","physicalDisplayVerified","screenshotsRetained","crossProcessBufferTransferVerified","gpuBufferImportVerified","concurrentBufferAccessVerified","physicalGpuVerified","gameGraphicsBufferTested","rawBufferIdsRetained","rawPixelsRetained"],false),"scope");
  req(all(a,["syntheticApkBuilt","syntheticApkInstalled","hardwareBufferCpuLayoutVerified","hardwareBufferParcelAliasVerified","hardwareBufferAliasSurvivedOwnerClose","appResultObserved","probeCompleted"],true)&&a.instrumentationResultCode===-1&&a.failureStage===undefined&&a.outcome==="hardware_buffer_cpu_layout_parcel_alias_owner_close_verified","result summary");
  req(a.emulatorVersion==="37.3.10"&&a.accelerationUsable===true&&a.emulatorProvisionExitCode===0&&a.runtimeDiagnostic?.sdkLauncherSelected===true&&a.runtimeDiagnostic?.launcherElfMachine===62&&a.runtimeDiagnostic?.sdkPackageVersion===a.emulatorVersion&&a.runtimeDiagnostic?.runtimeBannerVersion===a.emulatorVersion&&a.runtimeDiagnostic?.versionExitCode===0&&all(a.libpulseRepair,["attempted","installAttempted","verified"],true)&&a.runtimeDiagnostic?.libpulseCheck?.before?.status==="missing"&&a.runtimeDiagnostic?.libpulseCheck?.after?.status==="resolved","runtime identity");
  req(t?.negativeControlsRejected===277&&all(t,["oracleSelfTestPassed","singlePlaneAndStrideRequired","serialLockUnlockAndReleaseRequired","parcelAliasIdentityRequired","bidirectionalVisibilityRequired","postOwnerCloseReadRequired","partialNotPromoted"],true),"hardware buffer self-test");
  req(all(s,["inventoryOraclePassed","noBundledRetry","incompletePackageRejected","missingPackageFailureStops","initialDataLayoutOraclePassed","missingOrAmbiguousDataRejected"],true)&&s.rawSdkOutputRetained===false,"inventory self-test");
  const platform="platforms;android-35",tools="build-tools;35.0.0",image="system-images;android-35;google_apis;x86_64",inv=a.publicSdkInventory,p=inv?.packages,fin=inv?.finalInventory;
  const empty=v=>Array.isArray(v)&&v.length===0;
  const present=(v,rev,jar,layout)=>v?.state==="present"&&v.metadataMatches===true&&eq(v.revision,rev)&&empty(v.missingRequiredFiles)&&empty(v.nonExecutableTools)&&v.platformJarReadable===jar&&v.initialDataLayout===layout;
  req(inv?.policy==="inventory_first_verified_initial_data_layout_no_retry"&&inv.previousBundledInstallRepeated===false&&inv.availableGiBAtStart===87&&inv.outcome==="existing_and_individually_verified_packages"&&a.publicSdkInstallExitCode===undefined&&keys(p,[platform,tools,image])&&keys(fin,[platform,tools,image]),"SDK admission policy");
  req(p[platform].install===null&&p[platform].after===null&&present(p[platform].before,[2,0,0],true,null)&&present(fin[platform],[2,0,0],true,null)&&p[tools].install===null&&p[tools].after===null&&present(p[tools].before,[35,0,0],null,null)&&present(fin[tools],[35,0,0],null,null),"existing SDK packages");
  const x=p[image];
  req(x.before?.state==="absent"&&x.before.metadataMatches===false&&x.before.revision===null&&x.before.initialDataLayout===null&&x.install?.attempted===true&&x.install.exitCode===0&&empty(x.install.categories)&&present(x.after,[9,0,0],null,"official_empty_data_marker")&&present(fin[image],[9,0,0],null,"official_empty_data_marker"),"system image admission");
  const ndk=a.ndkInventory;
  req(ndk?.before?.state==="absent"&&ndk.before.revisionMatches===false&&ndk.before.compilerExecutable===false&&ndk.install?.attempted===true&&ndk.install.exitCode===0&&empty(ndk.install.categories)&&ndk.after?.state==="present"&&ndk.after.revisionMatches===true&&ndk.after.compilerExecutable===true,"NDK admission");
  const pkg=a.packageIdentity;
  req(keys(pkg,["elfMachine","elfClassBits","elfType","nativeLibraryEntries","librarySha256","apkSha256"])&&pkg.elfMachine===62&&pkg.elfClassBits===64&&pkg.elfType===3&&pkg.nativeLibraryEntries===1&&pkg.librarySha256==="17379ccf50528d5ffeb75ce8acf9d4cee483c35a5a30e8c419fee13257eb62a8"&&pkg.apkSha256==="d0265fef1aab3c70173472484087674de052ec66961841be3789a36f80856005","signed package identity");
  req(a.guestIdentity?.abi==="x86_64"&&a.guestIdentity.kernel==="x86_64"&&a.guestIdentity.api===35&&a.guestIdentity.bootRuntimeMatches===true,"guest identity");
  const app=a.application,flags=["identityVerified","libraryLoaded","supported","aliasDistinct","sameBufferId","ownerClosed","aliasSurvived","aliasClosed","parcelRecycled"];
  req(keys(app,["outcome","closes","phases","trace",...flags])&&app.outcome==="pass","application shape");
  req(all(app,flags,true)&&app.closes===2,"alias and owner lifecycle");
  const trace=["identity","library_loaded","supported","allocated","owner_write_1_checked","parcel_alias_verified","alias_read_1_checked","alias_write_2_checked","owner_read_2_checked","owner_closed","alias_read_2_after_close_checked","alias_closed","complete"];
  req(eq(app.trace,trace),"observed mapping and close order");
  req(Array.isArray(app.phases)&&app.phases.length===5,"phase inventory");
  const phaseExpected=[["owner_write_1",1,true],["alias_read_1",1,false],["alias_write_2",2,true],["owner_read_2",2,false],["alias_read_2_after_close",2,false]];
  const checksum=g=>{let h=2166136261;for(let y=0;y<9;y++)for(let x=0;x<13;x++)for(let c=0;c<4;c++)h=Math.imul(h^((g*71+x*13+y*29+c*37)&255),16777619)>>>0;return h;};
  const hashes=[3147098489,328622349];
  let written=0,matched=0,locks=0,unlocks=0,acquires=0,releases=0;
  for(let i=0;i<5;i++){
    const p=app.phases[i],[phase,g,write]=phaseExpected[i],v=p.native;
    req(keys(p,["phase","native","callerAndWrapperRetained"])&&p.phase===phase&&p.callerAndWrapperRetained===true,"phase and caller identity");
    req(keys(v,["machine","pointerBytes","uidMatches","pidMatches","width","height","layers","format","cpuUsageVerified","descStride","lockCode","planeCount","pixelStride","rowStride","bytesWritten","bytesMatched","hash","unlockCode","acquired","released"])&&v.machine===62&&v.pointerBytes===8&&v.uidMatches===1&&v.pidMatches===1,"native identity and shape");
    req(v.width===13&&v.height===9&&v.layers===1&&v.format===1&&v.cpuUsageVerified===1&&v.descStride===13&&v.planeCount===1&&v.pixelStride===4&&v.rowStride===52&&v.rowStride===v.descStride*v.pixelStride,"observed packed CPU layout");
    req(v.lockCode===0&&v.unlockCode===0&&v.acquired===1&&v.released===1,"serial mapping and reference lifecycle");
    req(v.bytesWritten===(write?468:0)&&v.bytesMatched===(write?0:468)&&v.hash===(write?0:hashes[g-1]),"exact logical pixel bytes and checksum");
    if(!write)req(v.hash===checksum(g),"independent checksum");
    written+=v.bytesWritten;matched+=v.bytesMatched;locks++;unlocks++;acquires+=v.acquired;releases+=v.released;
  }
  req(written===936&&matched===1404&&locks===5&&unlocks===5&&acquires===5&&releases===5,"byte and reference accounting");
  return {archivedRecordsChecked:1,run:r.run,elfMachine:62,width:13,height:9,layers:1,format:"RGBA_8888",descriptorStride:13,pixelStrideBytes:4,rowStrideBytes:52,logicalBytesPerImage:468,bytesWritten:written,exactReadByteComparisons:matched,postOwnerCloseReadBytes:468,distinctChecksums:2,locks,unlocks,acquires,releases,explicitCloses:2,observedEvents:13,sameBufferId:true,aliasSurvivedOwnerClose:true,crossProcessBufferTransferVerified:false,gpuBufferImportVerified:false,physicalGpuVerified:false,gameGraphicsBufferTested:false,nativeArm64RuntimeVerified:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkHardwareBufferArchiveNegatives(r){
  const cases=[
    ["archive identity",x=>x.job=0],["archive identity",x=>x.aggregate.sourceRevision="wrong"],["archive identity",x=>x.aggregate.run="0"],
    ...["gameApkBuilt","gameApkInstalled","privateAssetsUsed","externalProbeTargets","sharedGameplayVerified","physicalPhonePairVerified","nativeArm64Verified","vulkanPresentationVerified","physicalDisplayVerified","screenshotsRetained","crossProcessBufferTransferVerified","gpuBufferImportVerified","concurrentBufferAccessVerified","physicalGpuVerified","gameGraphicsBufferTested","rawBufferIdsRetained","rawPixelsRetained"].map(k=>["scope",x=>x.aggregate[k]=true]),
    ...["syntheticApkBuilt","syntheticApkInstalled","hardwareBufferCpuLayoutVerified","hardwareBufferParcelAliasVerified","hardwareBufferAliasSurvivedOwnerClose","appResultObserved","probeCompleted"].map(k=>["result summary",x=>x.aggregate[k]=false]),
    ["result summary",x=>x.aggregate.instrumentationResultCode=0],["result summary",x=>x.aggregate.failureStage="hardware_buffer"],
    ["runtime identity",x=>x.aggregate.runtimeDiagnostic.launcherElfMachine=183],["runtime identity",x=>x.aggregate.accelerationUsable=false],
    ["hardware buffer self-test",x=>x.oracleSelfTest.negativeControlsRejected=276],
    ...["oracleSelfTestPassed","singlePlaneAndStrideRequired","serialLockUnlockAndReleaseRequired","parcelAliasIdentityRequired","bidirectionalVisibilityRequired","postOwnerCloseReadRequired","partialNotPromoted"].map(k=>["hardware buffer self-test",x=>x.oracleSelfTest[k]=false]),
    ["inventory self-test",x=>x.inventorySelfTest.missingOrAmbiguousDataRejected=false],
    ["SDK admission policy",x=>x.aggregate.publicSdkInventory.previousBundledInstallRepeated=true],
    ["existing SDK packages",x=>x.aggregate.publicSdkInventory.packages["platforms;android-35"].install={attempted:true}],
    ["system image admission",x=>x.aggregate.publicSdkInventory.finalInventory["system-images;android-35;google_apis;x86_64"].initialDataLayout="raw"],
    ["NDK admission",x=>x.aggregate.ndkInventory.install.exitCode=1],["NDK admission",x=>x.aggregate.ndkInventory.after.compilerExecutable=false],
    ...["elfMachine","elfClassBits","elfType","nativeLibraryEntries"].map(k=>["signed package identity",x=>x.aggregate.packageIdentity[k]++]),
    ["signed package identity",x=>x.aggregate.packageIdentity.librarySha256="0".repeat(64)],["signed package identity",x=>x.aggregate.packageIdentity.apkSha256="0".repeat(64)],
    ["guest identity",x=>x.aggregate.guestIdentity.kernel="aarch64"],
    ...Object.keys(r.aggregate.application).map(k=>["application shape",x=>delete x.aggregate.application[k]]),
    ["application shape",x=>x.aggregate.application.outcome="incomplete"],["application shape",x=>x.aggregate.application.bufferId=123],
    ...["identityVerified","libraryLoaded","supported","aliasDistinct","sameBufferId","ownerClosed","aliasSurvived","aliasClosed","parcelRecycled"].map(k=>["alias and owner lifecycle",x=>x.aggregate.application[k]=false]),
    ["alias and owner lifecycle",x=>x.aggregate.application.closes=1],
    ...Array.from({length:13},(_,i)=>["observed mapping and close order",x=>x.aggregate.application.trace.splice(i,1)]),
    ...Array.from({length:12},(_,i)=>["observed mapping and close order",x=>{const t=x.aggregate.application.trace;[t[i],t[i+1]]=[t[i+1],t[i]]}]),
    ["phase inventory",x=>x.aggregate.application.phases.push(x.aggregate.application.phases[0])]
  ];
  for(let i=0;i<5;i++){
    cases.push(["phase inventory",x=>x.aggregate.application.phases.splice(i,1)]);
    cases.push(["phase and caller identity",x=>x.aggregate.application.phases[i].phase="wrong"],["phase and caller identity",x=>x.aggregate.application.phases[i].callerAndWrapperRetained=false],["phase and caller identity",x=>x.aggregate.application.phases[i].raw=[]]);
    for(const k of Object.keys(r.aggregate.application.phases[i].native))cases.push(["native identity and shape",x=>delete x.aggregate.application.phases[i].native[k]]);
    cases.push(["native identity and shape",x=>x.aggregate.application.phases[i].native.rawAddress=123]);
    for(const k of ["machine","pointerBytes","uidMatches","pidMatches"])cases.push(["native identity and shape",x=>x.aggregate.application.phases[i].native[k]++]);
    for(const k of ["width","height","layers","format","cpuUsageVerified","descStride","planeCount","pixelStride","rowStride"])cases.push(["observed packed CPU layout",x=>x.aggregate.application.phases[i].native[k]++]);
    for(const k of ["lockCode","unlockCode","acquired","released"])cases.push(["serial mapping and reference lifecycle",x=>x.aggregate.application.phases[i].native[k]++]);
    for(const k of ["bytesWritten","bytesMatched","hash"])cases.push(["exact logical pixel bytes and checksum",x=>x.aggregate.application.phases[i].native[k]++]);
    if(i<4)cases.push(["phase and caller identity",x=>{const p=x.aggregate.application.phases;[p[i],p[i+1]]=[p[i+1],p[i]]}]);
  }
  let rejected=0;
  for(const [why,mutate] of cases){const copy=JSON.parse(JSON.stringify(r));mutate(copy);let err;try{verifyHardwareBufferArchive(copy)}catch(e){err=e}if(err?.message!=="HARDWARE BUFFER: "+why)throw Error("mutation did not reject: "+why+" / "+err?.message);rejected++;}
  return rejected;
}

const hardwareBufferRecord=JSON.parse(readFileSync(new URL("./evidence/47607538112.json",import.meta.url),"utf8"));
const hardwareBufferArchive=verifyHardwareBufferArchive(hardwareBufferRecord);
const hardwareBufferNegatives=checkHardwareBufferArchiveNegatives(hardwareBufferRecord);

// Batch 39: exact observed remote CPU buffer identity, order, scope and lifetime.
function verifyHardwareTransferArchive(r,prior) {
  const assert=(ok,msg)=>{if(!ok)throw Error("HARDWARE TRANSFER: "+msg)};
  const equal=(x,y,p)=>{
    if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
    assert(Array.isArray(x)===Array.isArray(y),p);
    const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();
    assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
    for(const k of yk)equal(x[k],y[k],p+"."+k);
  };
  const fields=(ks,v)=>Object.fromEntries(ks.split(" ").map(k=>[k,v]));
  const sourceRevision="0379c7783907e6871aa18cddcd7831e342c64a10", run=47609203018;
  const hash=g=>{let h=2166136261;for(let y=0;y<9;y++)for(let x=0;x<13;x++)for(let c=0;c<4;c++)h=Math.imul(h^((g*71+x*13+y*29+c*37)&255),16777619)>>>0;return h};
  assert(hash(1)===3147098489&&hash(2)===328622349,"independent checksum");
  const phases=[["owner_write_1","client",1,true],["worker_read_1","worker",1,false],["worker_write_2","worker",2,true],["owner_read_2","client",2,false],["worker_read_2_after_close","worker",2,false]].map(([phase,process,g,write])=>({phase,process,native:{machine:62,pointerBytes:8,uidMatches:1,pidMatches:1,width:13,height:9,layers:1,format:1,cpuUsageVerified:1,descStride:13,lockCode:0,planeCount:1,pixelStride:4,rowStride:52,bytesWritten:write?468:0,bytesMatched:write?0:468,hash:write?0:hash(g),unlockCode:0,acquired:1,released:1},callerAndWrapperRetained:true}));
  const trace=["identity","library_loaded","supported","bind_returned","connected","allocated","owner_write_1_checked","transfer_sent","worker_read_1_checked","worker_write_2_checked","worker_ack","owner_read_2_checked","owner_closed","final_sent","worker_read_2_after_close_checked","worker_closed","final_ack","unbind_returned","complete"];
  // The observed admission subrecords are identical to the separately validated Batch 38 archive.
  const envKeys=["libpulseRepair","emulatorProvisionExitCode","runtimeDiagnostic","emulatorVersion","accelerationUsable","publicSdkInventory","ndkInventory","guestIdentity"];
  assert(prior.run===47607538112&&prior.aggregate.emulatorVersion==="37.3.10"&&prior.aggregate.guestIdentity.abi==="x86_64","reference archive");
  const env=Object.fromEntries(envKeys.map(k=>[k,prior.aggregate[k]]));
  const expected={run,job:145954738290,sourceRevision,aggregate:{schema:1,evidenceKind:"owned_single_x86_64_app_hardware_buffer_transfer",run:String(run),sourceRevision,
    ...fields("gameApkBuilt gameApkInstalled privateAssetsUsed externalProbeTargets sharedGameplayVerified physicalPhonePairVerified nativeArm64Verified vulkanPresentationVerified physicalDisplayVerified screenshotsRetained gpuBufferImportVerified concurrentBufferAccessVerified independentHostProcessInventoryVerified physicalGpuVerified gameGraphicsBufferTested rawBufferIdsRetained rawPixelsRetained rawProcessIdsRetained",false),
    ...fields("syntheticApkBuilt syntheticApkInstalled crossProcessBufferTransferVerified crossProcessBidirectionalVisibilityVerified remoteBufferSurvivedOwnerClose remoteBufferCloseVerified appResultObserved probeCompleted",true),
    ...env,
    packageIdentity:{elfMachine:62,elfClassBits:64,elfType:3,nativeLibraryEntries:1,librarySha256:"b4b18ca64cb761f9510c101dfa5622639f4cf3f107033c40f7ca1f65f6cff0ee",apkSha256:"8c9348b808fe2a2ca37db0d286d5503a772263b19c5bf20dec879c789f5d4895"},
    application:{outcome:"pass",...fields("identityVerified libraryLoaded supported sameBufferId distinctWorker requestUidVerified ownerClosed workerClosed clientRetained cleanupVerified",true),binds:1,connections:1,sends:2,replies:2,unbinds:1,unexpected:0,phases,trace},
    instrumentationResultCode:-1,outcome:"hardware_buffer_remote_transfer_bidirectional_visibility_and_owner_close_verified"},
    oracleSelfTest:{negativeControlsRejected:306,...fields("oracleSelfTestPassed actualRemoteTransferRequired sameBufferIdentityRequired serialBidirectionalVisibilityRequired postOwnerCloseRemoteReadRequired explicitRemoteCloseRequired partialNotPromoted",true)},
    inventorySelfTest:{...fields("inventoryOraclePassed noBundledRetry incompletePackageRejected missingPackageFailureStops initialDataLayoutOraclePassed missingOrAmbiguousDataRejected",true),rawSdkOutputRetained:false}};
  equal(r,expected,"record");
  const actual=r.aggregate.application.phases, sum=k=>actual.reduce((n,p)=>n+p.native[k],0);
  assert(sum("bytesWritten")===936&&sum("bytesMatched")===1404&&sum("acquired")===5&&sum("released")===5,"byte and reference accounting");
  return {archivedRecordsChecked:1,run,elfMachine:62,width:13,height:9,descriptorStride:13,pixelStrideBytes:4,rowStrideBytes:52,bytesWritten:936,exactReadByteComparisons:1404,postOwnerCloseRemoteReadBytes:468,distinctChecksums:2,locks:5,unlocks:5,acquires:5,releases:5,observedEvents:trace.length,binds:1,connections:1,sends:2,replies:2,unbinds:1,sameBufferId:true,distinctWorker:true,remoteBufferSurvivedOwnerClose:true,remoteBufferCloseVerified:true,crossProcessBufferTransferVerified:true,gpuBufferImportVerified:false,concurrentBufferAccessVerified:false,independentHostProcessInventoryVerified:false,physicalGpuVerified:false,gameGraphicsBufferTested:false,nativeArm64RuntimeVerified:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkHardwareTransferArchiveNegatives(r,prior){
  let rejected=0;
  const clone=x=>JSON.parse(JSON.stringify(x));
  const at=(x,path)=>path.reduce((v,k)=>v[k],x);
  const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyHardwareTransferArchive(copy,prior)}catch(e){err=e}if(!err?.message.startsWith("HARDWARE TRANSFER: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
  const walk=(v,path)=>{
    if(v===null||typeof v!=="object")return;
    if(Array.isArray(v)){
      trial(path,a=>a.push(null));
      for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}
    }else{
      trial(path,a=>a.unexpectedRawField=1);
      for(const k of Object.keys(v))trial(path,a=>delete a[k]);
    }
    for(const [k,x] of Object.entries(v)){
      if(x!==null&&typeof x==="object")walk(x,[...path,k]);
      else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});
    }
  };
  walk(r,[]);return rejected;
}

const hardwareTransferRecord=JSON.parse(readFileSync(new URL("./evidence/47609203018.json",import.meta.url),"utf8"));
const hardwareTransferArchive=verifyHardwareTransferArchive(hardwareTransferRecord,hardwareBufferRecord);
const hardwareTransferNegatives=checkHardwareTransferArchiveNegatives(hardwareTransferRecord,hardwareBufferRecord);

// Batch 40: exact observed owned native non-callback Looper lifecycle.
function verifyNativeLooperArchive(r,prior){
  const assert=(ok,msg)=>{if(!ok)throw Error("NATIVE LOOPER: "+msg)};
  const equal=(x,y,p)=>{
    if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
    assert(Array.isArray(x)===Array.isArray(y),p);
    const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();
    assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
    for(const k of yk)equal(x[k],y[k],p+"."+k);
  };
  const fields=(ks,v)=>Object.fromEntries(ks.split(" ").map(k=>[k,v]));
  const sourceRevision="3beeff3adca7f2c65036b54257824ea43fb2e608",run=47609908074;
  // Admission subrecords are identical to the already-checked Batch 39 observation.
  const envKeys=["libpulseRepair","emulatorProvisionExitCode","runtimeDiagnostic","emulatorVersion","accelerationUsable","publicSdkInventory","ndkInventory","guestIdentity"];
  assert(prior.run===47609203018&&prior.aggregate.guestIdentity.abi==="x86_64","reference archive");
  const env=Object.fromEntries(envKeys.map(k=>[k,prior.aggregate[k]]));
  const native={machine:62,pointerBytes:8,uidMatches:1,pidMatches:1,workerDistinct:1,workerIdentity:1,freshLooper:1,looperPrepared:1,fdFlags:1,adds:2,writes:4,readiness:2,firstId:101,firstValue:3+5,drainedFirst:1,removedWhileReadable:1,idleAfterRemove:1,pendingValue:11,drainedDetached:1,secondId:202,secondValue:13,drainedSecond:1,removes:2,finalIdle:1,fdClosed:1,workerCreated:1,workerJoined:1,eventCount:20};
  const trace=Array.from({length:20},(_,i)=>i+1);
  const expected={run,job:145956965743,sourceRevision,aggregate:{schema:1,evidenceKind:"owned_single_x86_64_app_native_looper",run:String(run),sourceRevision,
    ...fields("gameApkBuilt gameApkInstalled privateAssetsUsed externalProbeTargets sharedGameplayVerified physicalPhonePairVerified nativeArm64Verified vulkanPresentationVerified physicalDisplayVerified screenshotsRetained crossThreadLooperWakeVerified concurrentCallbackRetirementVerified schedulerPerformanceVerified gameEventLoopTested rawThreadIdsRetained rawDescriptorsRetained",false),
    ...fields("syntheticApkBuilt syntheticApkInstalled nativeLooperReadinessVerified nativeLooperDeregistrationVerified nativeLooperRearmAndRetirementVerified appResultObserved probeCompleted",true),
    ...env,
    packageIdentity:{elfMachine:62,elfClassBits:64,elfType:3,nativeLibraryEntries:1,librarySha256:"80c50c770d40c2d105ca424f0d229a95b97fa6353ca7fd4bb29b81da6a4f2f2c",apkSha256:"3b864033cddba6ed773c3c0bd79125c9bdef0f0739d02bbd1b0e7c82cee8f52e"},
    application:{outcome:"pass",identityVerified:true,libraryLoaded:true,javaCallerRetained:true,native,trace},
    instrumentationResultCode:-1,outcome:"native_looper_readiness_detach_preserved_counter_rearm_retirement_verified"},
    oracleSelfTest:{negativeControlsRejected:105,...fields("oracleSelfTestPassed nonCallbackReadinessRequired detachedReadableFdIdleRequired pendingCounterPreservedRequired freshRegistrationIdentityRequired removeCloseJoinRequired partialNotPromoted",true)},
    inventorySelfTest:{...fields("inventoryOraclePassed noBundledRetry incompletePackageRejected missingPackageFailureStops initialDataLayoutOraclePassed missingOrAmbiguousDataRejected",true),rawSdkOutputRetained:false}};
  equal(r,expected,"record");
  const v=r.aggregate.application.native;
  assert(v.firstValue===3+5&&v.pendingValue===11&&v.secondValue===13&&v.firstId!==v.secondId&&v.adds===v.removes&&v.eventCount===r.aggregate.application.trace.length,"counter and lifecycle accounting");
  return {archivedRecordsChecked:1,run,elfMachine:62,registrationIds:[v.firstId,v.secondId],counterValues:[v.firstValue,v.pendingValue,v.secondValue],adds:v.adds,removes:v.removes,writes:v.writes,readinessNotifications:v.readiness,drainedCounters:v.drainedFirst+v.drainedDetached+v.drainedSecond,observedTimeouts:v.idleAfterRemove+v.finalIdle,removedWhileReadable:true,pendingCounterPreserved:true,fdClosed:true,workerJoined:true,observedEvents:v.eventCount,crossThreadLooperWakeVerified:false,concurrentCallbackRetirementVerified:false,schedulerPerformanceVerified:false,gameEventLoopTested:false,nativeArm64RuntimeVerified:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkNativeLooperArchiveNegatives(r,prior){
  let rejected=0;
  const clone=x=>JSON.parse(JSON.stringify(x));
  const at=(x,path)=>path.reduce((v,k)=>v[k],x);
  const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyNativeLooperArchive(copy,prior)}catch(e){err=e}if(!err?.message.startsWith("NATIVE LOOPER: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
  const walk=(v,path)=>{
    if(v===null||typeof v!=="object")return;
    if(Array.isArray(v)){
      trial(path,a=>a.push(null));
      for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}
    }else{
      trial(path,a=>a.unexpectedRawField=1);
      for(const k of Object.keys(v))trial(path,a=>delete a[k]);
    }
    for(const [k,x] of Object.entries(v)){
      if(x!==null&&typeof x==="object")walk(x,[...path,k]);
      else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});
    }
  };
  walk(r,[]);return rejected;
}

const nativeLooperRecord=JSON.parse(readFileSync(new URL("./evidence/47609908074.json",import.meta.url),"utf8"));
const nativeLooperArchive=verifyNativeLooperArchive(nativeLooperRecord,hardwareTransferRecord);
const nativeLooperNegatives=checkNativeLooperArchiveNegatives(nativeLooperRecord,hardwareTransferRecord);

// Batch 41: exact owned dynamic module resolution and surviving reference evidence.
function verifyNativeLoaderArchive(r,prior){
  const assert=(ok,msg)=>{if(!ok)throw Error("NATIVE LOADER: "+msg)};
  const equal=(x,y,p)=>{
    if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
    assert(Array.isArray(x)===Array.isArray(y),p);
    const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();
    assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
    for(const k of yk)equal(x[k],y[k],p+"."+k);
  };
  const fields=(ks,v)=>Object.fromEntries(ks.split(" ").map(k=>[k,v]));
  const sourceRevision="c2789c5586f20ac357199ccb01900ee47799d819",run=47610804845;
  const envKeys=["libpulseRepair","emulatorProvisionExitCode","runtimeDiagnostic","emulatorVersion","accelerationUsable","publicSdkInventory","ndkInventory","guestIdentity"];
  assert(prior.run===47609908074&&prior.aggregate.guestIdentity.abi==="x86_64","reference archive");
  const env=Object.fromEntries(envKeys.map(k=>[k,prior.aggregate[k]]));
  const native={machine:62,pointerBytes:8,uidMatches:1,pidMatches:1,ownedPathFormed:1,openA:1,missingSymbolRejected:1,errorConsumed:1,lookupA:1,modulePathA:1,versionA:4101,initialValue:0,setA:111,openB:1,lookupB:1,modulePathB:1,versionB:4101,sharedValueB:111,setB:222,observedByA:222,closeA:1,lookupAfterClose:1,modulePathAfterClose:1,versionAfterClose:4101,survivingValue:222,setSurvivor:333,readSurvivor:333,closeB:1,callerTidRetained:1,eventCount:17};
  const trace=Array.from({length:17},(_,i)=>i+1);
  const expected={run,job:145959823657,sourceRevision,aggregate:{schema:1,evidenceKind:"owned_single_x86_64_app_native_loader",run:String(run),sourceRevision,
    ...fields("gameApkBuilt gameApkInstalled privateAssetsUsed externalProbeTargets sharedGameplayVerified physicalPhonePairVerified nativeArm64Verified vulkanPresentationVerified physicalDisplayVerified screenshotsRetained concurrentLoaderAccessVerified moduleUnmappedAfterLastCloseVerified loaderPerformanceVerified gameNativeModuleTested rawThreadIdsRetained rawHandlesPathsOrAddressesRetained",false),
    ...fields("syntheticApkBuilt syntheticApkInstalled nativeModuleSymbolVerified nativeModuleSharedReferenceVerified nativeModuleRetainedReferenceVerified appResultObserved probeCompleted",true),
    ...env,
    packageIdentity:{elfMachine:62,elfClassBits:64,elfType:3,nativeLibraryEntries:2,moduleElfMachine:62,moduleElfClassBits:64,moduleElfType:3,librarySha256:"6d4dc47a635899ca5dad98993446ad6096ef6c2296aa043c6a43db71f84d4b6c",moduleSha256:"fbea34acccb4115f2c2d2087f4a024e088eb159e9d32c33bed3019d0f0dcca77",apkSha256:"d5b423815bb572d02e0d5bdc55fec607ff5f3f3ccb2f4a9f07599fadacfc3ee3",noDirectModuleDependency:true,moduleExportVerified:true},
    application:{outcome:"pass",identityVerified:true,libraryLoaded:true,javaCallerRetained:true,native,trace},
    instrumentationResultCode:-1,outcome:"native_loader_symbol_shared_reference_surviving_reference_verified"},
    oracleSelfTest:{negativeControlsRejected:103,...fields("oracleSelfTestPassed missingSymbolErrorRequired ownedModulePathRequired sharedModuleStateRequired freshLookupAfterFirstCloseRequired twoSuccessfulClosesRequired partialNotPromoted",true)},
    inventorySelfTest:{...fields("inventoryOraclePassed noBundledRetry incompletePackageRejected missingPackageFailureStops initialDataLayoutOraclePassed missingOrAmbiguousDataRejected",true),rawSdkOutputRetained:false}};
  equal(r,expected,"record");
  const v=r.aggregate.application.native;
  assert(v.setA===v.sharedValueB&&v.setB===v.observedByA&&v.setB===v.survivingValue&&v.setSurvivor===v.readSurvivor&&v.versionA===v.versionB&&v.versionB===v.versionAfterClose&&v.openA+v.openB===v.closeA+v.closeB&&v.eventCount===r.aggregate.application.trace.length,"module state and reference accounting");
  return {archivedRecordsChecked:1,run,elfMachine:62,nativeLibraryEntries:2,opens:v.openA+v.openB,closes:v.closeA+v.closeB,symbolResolutions:v.lookupA+v.lookupB+v.lookupAfterClose,missingSymbolsRejected:v.missingSymbolRejected,moduleVersion:v.versionA,initialValue:v.initialValue,sharedValueB:v.sharedValueB,observedByA:v.observedByA,survivingValue:v.survivingValue,finalValue:v.readSurvivor,observedEvents:v.eventCount,noDirectModuleDependency:true,retainedReferenceVerified:true,concurrentLoaderAccessVerified:false,moduleUnmappedAfterLastCloseVerified:false,loaderPerformanceVerified:false,gameNativeModuleTested:false,nativeArm64RuntimeVerified:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkNativeLoaderArchiveNegatives(r,prior){
  let rejected=0;
  const clone=x=>JSON.parse(JSON.stringify(x));
  const at=(x,path)=>path.reduce((v,k)=>v[k],x);
  const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyNativeLoaderArchive(copy,prior)}catch(e){err=e}if(!err?.message.startsWith("NATIVE LOADER: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
  const walk=(v,path)=>{
    if(v===null||typeof v!=="object")return;
    if(Array.isArray(v)){
      trial(path,a=>a.push(null));
      for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}
    }else{
      trial(path,a=>a.unexpectedRawField=1);
      for(const k of Object.keys(v))trial(path,a=>delete a[k]);
    }
    for(const [k,x] of Object.entries(v)){
      if(x!==null&&typeof x==="object")walk(x,[...path,k]);
      else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});
    }
  };
  walk(r,[]);return rejected;
}

const nativeLoaderRecord=JSON.parse(readFileSync(new URL("./evidence/47610804845.json",import.meta.url),"utf8"));
const nativeLoaderArchive=verifyNativeLoaderArchive(nativeLoaderRecord,nativeLooperRecord);
const nativeLoaderNegatives=checkNativeLoaderArchiveNegatives(nativeLoaderRecord,nativeLooperRecord);

// Batch 42: exact observed bounded native file mapping isolation and lifetime.
function verifyNativeFileMappingArchive(r,prior){
  const assert=(ok,msg)=>{if(!ok)throw Error("NATIVE FILE MAPPING: "+msg)};
  const equal=(x,y,p)=>{
    if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
    assert(Array.isArray(x)===Array.isArray(y),p);
    const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();
    assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
    for(const k of yk)equal(x[k],y[k],p+"."+k);
  };
  const fields=(ks,v)=>Object.fromEntries(ks.split(" ").map(k=>[k,v]));
  const sourceRevision="6fe46bd8134f69865ac607c44752db8550a6b710",run=47611596961,p=4096;
  const envKeys=["libpulseRepair","emulatorProvisionExitCode","runtimeDiagnostic","emulatorVersion","accelerationUsable","publicSdkInventory","ndkInventory","guestIdentity"];
  assert(prior.run===47610804845&&prior.aggregate.guestIdentity.abi==="x86_64","reference archive");
  const env=Object.fromEntries(envKeys.map(k=>[k,prior.aggregate[k]]));
  const hash=g=>{let h=2166136261;for(let i=0;i<p;i++)h=Math.imul(h^((g*67+i*13+Math.floor(i/17)*29)&255),16777619)>>>0;return h};
  const observations={privateInitial:21,sharedInitial:21,privateModified:22,sharedAfterPrivate:21,fileAfterPrivate:21,sharedAfterClose:21,sharedModified:23,firstPage:11,middlePage:23,lastPage:31};
  const readbacks=Object.fromEntries(Object.entries(observations).flatMap(([k,g])=>[[k+"Matches",p],[k+"Hash",hash(g)]]));
  const native={machine:62,pointerBytes:8,uidMatches:1,pidMatches:1,pageBytes:p,fileBytes:3*p,dirOwned:1,fileOwned:1,initialSizeVerified:1,initialWriteBytes:3*p,maps:2,privateWriteBytes:p,privateUnmapped:1,ownerClosed:1,sharedWriteBytes:p,syncSucceeded:1,reopenedSameFile:1,eofVerified:1,readerClosed:1,sharedUnmapped:1,unlinked:1,absentVerified:1,dirClosed:1,callerRetained:1,eventCount:19,...readbacks};
  const trace=Array.from({length:19},(_,i)=>i+1);
  const expected={run,job:145962291248,sourceRevision,aggregate:{schema:1,evidenceKind:"owned_single_x86_64_app_native_file_mapping",run:String(run),sourceRevision,
    ...fields("gameApkBuilt gameApkInstalled privateAssetsUsed externalProbeTargets sharedGameplayVerified physicalPhonePairVerified nativeArm64Verified vulkanPresentationVerified physicalDisplayVerified screenshotsRetained concurrentMappingAccessVerified physicalStorageDurabilityVerified mappingPerformanceVerified gameFileMappingTested rawThreadIdsRetained rawPathsDescriptorsOrAddressesRetained",false),
    ...fields("syntheticApkBuilt syntheticApkInstalled nativePrivateFileMappingIsolationVerified nativeSharedMappingAfterFdCloseVerified nativeFileMappingReopenAndCleanupVerified appResultObserved probeCompleted",true),
    ...env,
    packageIdentity:{elfMachine:62,elfClassBits:64,elfType:3,nativeLibraryEntries:1,librarySha256:"89732c659bb29aed000cc17cb51bddac89008b7cafe1a430475b741148cee9bc",apkSha256:"726ce2cd996f27d50947821c65ef46d30fa88e54b2e4779758f95ba8ee609d7c"},
    application:{outcome:"pass",identityVerified:true,libraryLoaded:true,javaCallerRetained:true,native,trace},
    instrumentationResultCode:-1,outcome:"native_file_mapping_private_isolation_shared_visibility_after_fd_close_verified"},
    oracleSelfTest:{negativeControlsRejected:137,...fields("oracleSelfTestPassed pageSizeAndOffsetRequired privateMappingIsolationRequired sharedMappingAfterFdCloseRequired reopenedFileAndAdjacentPagesRequired syncUnmapAndCleanupRequired partialNotPromoted",true)},
    inventorySelfTest:{...fields("inventoryOraclePassed noBundledRetry incompletePackageRejected missingPackageFailureStops initialDataLayoutOraclePassed missingOrAmbiguousDataRejected",true),rawSdkOutputRetained:false}};
  equal(r,expected,"record");
  const v=r.aggregate.application.native,readBytes=Object.keys(observations).reduce((n,k)=>n+v[k+"Matches"],0),writeBytes=v.initialWriteBytes+v.privateWriteBytes+v.sharedWriteBytes;
  assert(readBytes===10*p&&writeBytes===5*p&&v.maps===v.privateUnmapped+v.sharedUnmapped&&v.eventCount===r.aggregate.application.trace.length&&new Set(Object.values(observations).map(hash)).size===5,"file mapping accounting");
  return {archivedRecordsChecked:1,run,elfMachine:62,pageBytes:p,fileBytes:v.fileBytes,maps:v.maps,unmaps:v.privateUnmapped+v.sharedUnmapped,initialWriteBytes:v.initialWriteBytes,privateWriteBytes:v.privateWriteBytes,sharedWriteBytes:v.sharedWriteBytes,totalWriteBytes:writeBytes,readObservations:10,exactReadByteComparisons:readBytes,distinctChecksums:5,privateIsolationVerified:true,sharedAfterFdCloseVerified:true,independentReopenVerified:true,adjacentPagesVerified:true,syncSucceeded:true,cleanupVerified:true,observedEvents:v.eventCount,concurrentMappingAccessVerified:false,physicalStorageDurabilityVerified:false,mappingPerformanceVerified:false,gameFileMappingTested:false,nativeArm64RuntimeVerified:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkNativeFileMappingArchiveNegatives(r,prior){
  let rejected=0;
  const clone=x=>JSON.parse(JSON.stringify(x));
  const at=(x,path)=>path.reduce((v,k)=>v[k],x);
  const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyNativeFileMappingArchive(copy,prior)}catch(e){err=e}if(!err?.message.startsWith("NATIVE FILE MAPPING: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
  const walk=(v,path)=>{
    if(v===null||typeof v!=="object")return;
    if(Array.isArray(v)){
      trial(path,a=>a.push(null));
      for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}
    }else{
      trial(path,a=>a.unexpectedRawField=1);
      for(const k of Object.keys(v))trial(path,a=>delete a[k]);
    }
    for(const [k,x] of Object.entries(v)){
      if(x!==null&&typeof x==="object")walk(x,[...path,k]);
      else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});
    }
  };
  walk(r,[]);return rejected;
}

const nativeFileMappingRecord=JSON.parse(readFileSync(new URL("./evidence/47611596961.json",import.meta.url),"utf8"));
const nativeFileMappingArchive=verifyNativeFileMappingArchive(nativeFileMappingRecord,nativeLoaderRecord);
const nativeFileMappingNegatives=checkNativeFileMappingArchiveNegatives(nativeFileMappingRecord,nativeLoaderRecord);

// Batch 43: exact observed monotonic timer descriptor cancellation and rearm.
function verifyNativeTimerFdArchive(r,prior){
  const assert=(ok,msg)=>{if(!ok)throw Error("NATIVE TIMERFD: "+msg)};
  const equal=(x,y,p)=>{
    if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
    assert(Array.isArray(x)===Array.isArray(y),p);
    const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();
    assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
    for(const k of yk)equal(x[k],y[k],p+"."+k);
  };
  const fields=(ks,v)=>Object.fromEntries(ks.split(" ").map(k=>[k,v]));
  const sourceRevision="03480ba7578e2205e1f9f5858a8986e7e848785c",run=47612392855;
  const envKeys=["libpulseRepair","emulatorProvisionExitCode","runtimeDiagnostic","emulatorVersion","accelerationUsable","publicSdkInventory","ndkInventory","guestIdentity"];
  assert(prior.run===47611596961&&prior.aggregate.guestIdentity.abi==="x86_64","reference archive");
  const env=Object.fromEntries(envKeys.map(k=>[k,prior.aggregate[k]]));
  const native={machine:62,pointerBytes:8,uidMatches:1,pidMatches:1,timerCreated:1,fdFlags:1,initialIdle:1,initialDisarmed:1,arms:4,disarms:2,pendingBeforeCancel:1,remainingOnCancel:1,afterPendingCancelIdle:1,afterPendingCancelDisarmed:1,firstReady:1,firstCount:1,firstDrained:1,firstDisarmed:1,unreadReady:1,unreadDisarmed:1,afterUnreadCancelIdle:1,afterUnreadCancelDisarmed:1,absoluteArm:1,finalReady:1,finalCount:1,finalDrained:1,finalDisarmed:1,fdClosed:1,callerRetained:1,eventCount:19};
  const trace=Array.from({length:19},(_,i)=>i+1);
  const expected={run,job:145964774331,sourceRevision,aggregate:{schema:1,evidenceKind:"owned_single_x86_64_app_native_timerfd",run:String(run),sourceRevision,
    ...fields("gameApkBuilt gameApkInstalled privateAssetsUsed externalProbeTargets sharedGameplayVerified physicalPhonePairVerified nativeArm64Verified vulkanPresentationVerified physicalDisplayVerified screenshotsRetained concurrentTimerAccessVerified periodicTimerCoalescingVerified schedulerPerformanceVerified gameTimerLoopTested rawThreadIdsRetained rawDescriptorsRetained",false),
    ...fields("syntheticApkBuilt syntheticApkInstalled nativeTimerfdPendingCancellationVerified nativeTimerfdUnreadCancellationVerified nativeTimerfdFreshOneShotVerified appResultObserved probeCompleted",true),
    ...env,
    packageIdentity:{elfMachine:62,elfClassBits:64,elfType:3,nativeLibraryEntries:1,librarySha256:"5d00785aa8bf41a820f7419308dfa9a84b8325742d3af3c67c7c4433cd0b9285",apkSha256:"37fb23fa238bbd3e590121f0dbc48533cb2eb6d4bc41520cab5f2b10f29f29af"},
    application:{outcome:"pass",identityVerified:true,libraryLoaded:true,javaCallerRetained:true,native,trace},
    instrumentationResultCode:-1,outcome:"native_timerfd_pending_and_unread_cancel_fresh_one_shot_verified"},
    oracleSelfTest:{negativeControlsRejected:107,...fields("oracleSelfTestPassed pendingCancellationRequired unreadReadinessCancellationRequired exactOneShotCountsRequired absoluteRearmRequired disarmAndCloseRequired partialNotPromoted",true)},
    inventorySelfTest:{...fields("inventoryOraclePassed noBundledRetry incompletePackageRejected missingPackageFailureStops initialDataLayoutOraclePassed missingOrAmbiguousDataRejected",true),rawSdkOutputRetained:false}};
  equal(r,expected,"record");
  const v=r.aggregate.application.native;
  const readiness=v.firstReady+v.unreadReady+v.finalReady,readCounts=v.firstCount+v.finalCount,idleChecks=v.initialIdle+v.pendingBeforeCancel+v.afterPendingCancelIdle+v.firstDrained+v.afterUnreadCancelIdle+v.finalDrained;
  assert(v.arms===v.disarms+readCounts&&readiness===readCounts+v.unreadReady&&idleChecks===6&&v.eventCount===r.aggregate.application.trace.length,"timer lifecycle accounting");
  return {archivedRecordsChecked:1,run,elfMachine:62,arms:v.arms,explicitDisarms:v.disarms,readinessNotifications:readiness,exactCounterReads:2,readCounts:[v.firstCount,v.finalCount],unreadReadinessCleared:v.unreadReady,idleChecks,observedEvents:v.eventCount,pendingCancellationVerified:true,unreadCancellationVerified:true,absoluteRearmVerified:true,fdClosed:true,concurrentTimerAccessVerified:false,periodicTimerCoalescingVerified:false,schedulerPerformanceVerified:false,gameTimerLoopTested:false,nativeArm64RuntimeVerified:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkNativeTimerFdArchiveNegatives(r,prior){
  let rejected=0;
  const clone=x=>JSON.parse(JSON.stringify(x));
  const at=(x,path)=>path.reduce((v,k)=>v[k],x);
  const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyNativeTimerFdArchive(copy,prior)}catch(e){err=e}if(!err?.message.startsWith("NATIVE TIMERFD: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
  const walk=(v,path)=>{
    if(v===null||typeof v!=="object")return;
    if(Array.isArray(v)){
      trial(path,a=>a.push(null));
      for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}
    }else{
      trial(path,a=>a.unexpectedRawField=1);
      for(const k of Object.keys(v))trial(path,a=>delete a[k]);
    }
    for(const [k,x] of Object.entries(v)){
      if(x!==null&&typeof x==="object")walk(x,[...path,k]);
      else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});
    }
  };
  walk(r,[]);return rejected;
}

const nativeTimerFdRecord=JSON.parse(readFileSync(new URL("./evidence/47612392855.json",import.meta.url),"utf8"));
const nativeTimerFdArchive=verifyNativeTimerFdArchive(nativeTimerFdRecord,nativeFileMappingRecord);
const nativeTimerFdNegatives=checkNativeTimerFdArchiveNegatives(nativeTimerFdRecord,nativeFileMappingRecord);

// Batch 44: observed anonymous sequenced-packet boundaries, truncation and half-close.
function verifyNativeSeqpacketArchive(r,prior){
  const assert=(ok,msg)=>{if(!ok)throw Error("NATIVE SEQPACKET: "+msg)};
  const equal=(x,y,p)=>{
    if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
    assert(Array.isArray(x)===Array.isArray(y),p);
    const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();
    assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
    for(const k of yk)equal(x[k],y[k],p+"."+k);
  };
  const fields=(ks,v)=>Object.fromEntries(ks.split(" ").map(k=>[k,v]));
  const sourceRevision="22c646a4655d6511b7d8db285f7054945a52648b",run=47613230851;
  const envKeys=["libpulseRepair","emulatorProvisionExitCode","runtimeDiagnostic","emulatorVersion","accelerationUsable","publicSdkInventory","ndkInventory","guestIdentity"];
  assert(prior.run===47612392855&&prior.aggregate.guestIdentity.abi==="x86_64","reference archive");
  const env=Object.fromEntries(envKeys.map(k=>[k,prior.aggregate[k]]));
  env.publicSdkInventory={...env.publicSdkInventory,availableGiBAtStart:83};
  const hash=(g,n)=>{let h=2166136261;for(let i=0;i<n;i++)h=Math.imul(h^((g*71+i*29+(i>>2)*17)&255),16777619)>>>0;return h};
  const native={machine:62,pointerBytes:8,uidMatches:1,pidMatches:1,pairCreated:1,socketTypes:2,fdFlags:2,peerIdentities:2,initialIdleA:1,initialIdleB:1,sendFirst:37,sendOversized:113,sendThird:41,peekBytes:37,peekHash:hash(1,37),firstBytes:37,firstHash:hash(1,37),truncatedReportedBytes:113,truncatedCopiedBytes:29,truncatedHash:hash(2,29),truncationFlag:1,tailUntouched:1,thirdBytes:41,thirdHash:hash(3,41),drainedB:1,shutdownA:1,eofB:1,reverseSent:23,reverseBytes:23,reverseHash:hash(4,23),drainedA:1,shutdownB:1,eofA:1,closedA:1,closedB:1,callerRetained:1,eventCount:19};
  const trace=Array.from({length:19},(_,i)=>i+1);
  const expected={run,job:145967442274,sourceRevision,aggregate:{schema:1,evidenceKind:"owned_single_x86_64_app_native_seqpacket",run:String(run),sourceRevision,
    ...fields("gameApkBuilt gameApkInstalled privateAssetsUsed externalProbeTargets sharedGameplayVerified physicalPhonePairVerified nativeArm64Verified vulkanPresentationVerified physicalDisplayVerified screenshotsRetained concurrentSocketAccessVerified crossProcessSocketVerified socketPerformanceVerified gameTransportTested rawThreadIdsRetained rawDescriptorsRetained",false),
    ...fields("syntheticApkBuilt syntheticApkInstalled nativeSeqpacketBoundariesVerified nativeSeqpacketTruncationVerified nativeSeqpacketHalfCloseVerified appResultObserved probeCompleted",true),
    ...env,
    packageIdentity:{elfMachine:62,elfClassBits:64,elfType:3,nativeLibraryEntries:1,librarySha256:"3f60a8d1e362ff4924269e994b72c8943675a17047030f9e042817e8fa6280f2",apkSha256:"eff5f2d58664626837e869e6545f228070c57f326b43a8ecf61352b59d479c9d"},
    application:{outcome:"pass",identityVerified:true,libraryLoaded:true,javaCallerRetained:true,native,trace},
    instrumentationResultCode:-1,outcome:"native_seqpacket_record_boundary_truncation_and_half_close_verified"},
    oracleSelfTest:{negativeControlsRejected:121,...fields("oracleSelfTestPassed ownedPairIdentityRequired peekAndRecordBoundariesRequired truncationAndFollowingRecordRequired halfCloseReverseDirectionRequired exactBytesAndCloseRequired partialNotPromoted",true)},
    inventorySelfTest:{...fields("inventoryOraclePassed noBundledRetry incompletePackageRejected missingPackageFailureStops initialDataLayoutOraclePassed missingOrAmbiguousDataRejected",true),rawSdkOutputRetained:false}};
  equal(r,expected,"record");
  const v=r.aggregate.application.native;
  const sent=v.sendFirst+v.sendOversized+v.sendThird+v.reverseSent,copied=v.firstBytes+v.truncatedCopiedBytes+v.thirdBytes+v.reverseBytes,discarded=v.truncatedReportedBytes-v.truncatedCopiedBytes;
  assert(sent===214&&copied===130&&discarded===84&&sent===copied+discarded&&copied+v.peekBytes===167&&v.peekHash===v.firstHash&&v.closedA+v.closedB===2&&v.eventCount===r.aggregate.application.trace.length&&new Set([v.firstHash,v.truncatedHash,v.thirdHash,v.reverseHash]).size===4,"message accounting");
  return {archivedRecordsChecked:1,run,elfMachine:62,verifiedSocketTypes:v.socketTypes,peerIdentities:v.peerIdentities,sentMessages:4,sentBytes:sent,consumedMessages:4,copiedBytes:copied,peekBytes:v.peekBytes,exactReadByteComparisons:copied+v.peekBytes,discardedBytes:discarded,reportedOversizedBytes:v.truncatedReportedBytes,distinctChecksums:4,halfCloses:v.shutdownA+v.shutdownB,eofObservations:v.eofA+v.eofB,closedDescriptors:v.closedA+v.closedB,observedEvents:v.eventCount,recordBoundariesVerified:true,truncationVerified:true,followingRecordVerified:true,reverseAfterHalfCloseVerified:true,concurrentSocketAccessVerified:false,crossProcessSocketVerified:false,socketPerformanceVerified:false,gameTransportTested:false,nativeArm64RuntimeVerified:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkNativeSeqpacketArchiveNegatives(r,prior){
  let rejected=0;
  const clone=x=>JSON.parse(JSON.stringify(x));
  const at=(x,path)=>path.reduce((v,k)=>v[k],x);
  const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyNativeSeqpacketArchive(copy,prior)}catch(e){err=e}if(!err?.message.startsWith("NATIVE SEQPACKET: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
  const walk=(v,path)=>{
    if(v===null||typeof v!=="object")return;
    if(Array.isArray(v)){
      trial(path,a=>a.push(null));
      for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}
    }else{
      trial(path,a=>a.unexpectedRawField=1);
      for(const k of Object.keys(v))trial(path,a=>delete a[k]);
    }
    for(const [k,x] of Object.entries(v)){
      if(x!==null&&typeof x==="object")walk(x,[...path,k]);
      else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});
    }
  };
  walk(r,[]);return rejected;
}

const nativeSeqpacketRecord=JSON.parse(readFileSync(new URL("./evidence/47613230851.json",import.meta.url),"utf8"));
const nativeSeqpacketArchive=verifyNativeSeqpacketArchive(nativeSeqpacketRecord,nativeTimerFdRecord);
const nativeSeqpacketNegatives=checkNativeSeqpacketArchiveNegatives(nativeSeqpacketRecord,nativeTimerFdRecord);

// Batch 45: observed ES3 pixel pack offset readback and fence/map epochs.
function verifyEglPixelPackArchive(r,prior){
  const assert=(ok,msg)=>{if(!ok)throw Error("EGL PIXEL PACK: "+msg)};
  const equal=(x,y,p)=>{
    if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
    assert(Array.isArray(x)===Array.isArray(y),p);
    const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();
    assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
    for(const k of yk)equal(x[k],y[k],p+"."+k);
  };
  const fields=(ks,v)=>Object.fromEntries(ks.split(" ").map(k=>[k,v]));
  const sourceRevision="edd857f6d7c06000f9d6d6e5a4648e1b3c874430",run=47613892970;
  const envKeys=["libpulseRepair","emulatorProvisionExitCode","runtimeDiagnostic","emulatorVersion","accelerationUsable","publicSdkInventory","guestIdentity"];
  assert(prior.run===47613230851&&prior.aggregate.guestIdentity.abi==="x86_64","reference archive");
  const env=Object.fromEntries(envKeys.map(k=>[k,prior.aggregate[k]]));
  env.publicSdkInventory={...env.publicSdkInventory,availableGiBAtStart:87};
  const hash=g=>{let h=2166136261;for(let y=0;y<8;y++)for(let x=0;x<8;x++){const c=g===1?(x<4?[255,0,0,255]:[0,255,0,255]):(y<4?[0,0,255,255]:[255,255,255,255]);for(const b of c)h=Math.imul(h^b,16777619)>>>0;}return h};
  const observed={eglError:12288,glError:0,eglMajor:1,eglMinor:4,clientVersion:3,identityVerified:1,configVerified:1,currentVerified:1,width:8,height:8,bufferBytes:640,offsetA:32,offsetB:320,pixelBytes:256,buffersAllocated:1,storesInitialized:1,completeGuards:6,clears:4,readCommands:2,fencesCreated:2,fencesSignaled:2,fencesDeleted:2,maps:2,unmaps:2,firstPixelsMatched:64,firstHash:hash(1),secondPixelsMatched:64,secondHash:hash(2),firstPreservedPixels:64,firstPreservedHash:hash(1),firstGuardsMatched:384,secondGuardsMatched:128,bufferDeleted:1,unbound:1,surfaceDestroyed:1,contextDestroyed:1,displayTerminated:1,threadReleased:1,noCurrent:1,eventCount:19};
  const trace=Array.from({length:19},(_,i)=>i+1);
  const expected={run,job:145969523446,sourceRevision,aggregate:{schema:1,evidenceKind:"owned_single_x86_64_app_egl_pixel_pack",run:String(run),sourceRevision,
    ...fields("gameApkBuilt gameApkInstalled privateAssetsUsed externalProbeTargets sharedGameplayVerified physicalPhonePairVerified nativeArm64Verified vulkanPresentationVerified physicalDisplayVerified screenshotsRetained incompleteFramebufferRejected incompleteClearErrorTested physicalGpuVerified gameRendererTested rawPixelsRetained rawGlHandlesRetained physicalGpuPerformanceVerified",false),
    ...fields("syntheticApkBuilt syntheticApkInstalled completeTargetGuardsVerified pixelPackOffsetReadbackVerified pixelPackFenceMapVerified pixelPackRangePreservationVerified appResultObserved probeCompleted",true),
    ...env,application:{outcome:"pass",observed,trace},instrumentationResultCode:-1,outcome:"egl_pixel_pack_fenced_offset_readback_and_preservation_verified"},
    oracleSelfTest:{negativeControlsRejected:123,...fields("oracleSelfTestPassed completeTargetsRequired twoFenceMapEpochsRequired offsetAndGuardBytesRequired firstRangePreservationRequired exactPixelDigestsRequired cleanupRequired partialNotPromoted",true)},
    inventorySelfTest:{...fields("inventoryOraclePassed noBundledRetry incompletePackageRejected missingPackageFailureStops initialDataLayoutOraclePassed missingOrAmbiguousDataRejected",true),rawSdkOutputRetained:false}};
  equal(r,expected,"record");
  const v=r.aggregate.application.observed;
  const pixels=v.width*v.height,readbacks=v.firstPixelsMatched+v.secondPixelsMatched+v.firstPreservedPixels,guardBytes=v.firstGuardsMatched+v.secondGuardsMatched;
  assert(v.pixelBytes===pixels*4&&v.offsetA>0&&v.offsetA+v.pixelBytes<v.offsetB&&v.offsetB+v.pixelBytes<v.bufferBytes&&v.firstGuardsMatched===v.bufferBytes-v.pixelBytes&&v.secondGuardsMatched===v.bufferBytes-2*v.pixelBytes&&v.completeGuards===v.clears+v.readCommands&&v.fencesCreated===v.fencesSignaled&&v.fencesSignaled===v.fencesDeleted&&v.maps===v.unmaps&&v.maps===v.readCommands&&readbacks===3*pixels&&guardBytes===512&&v.firstHash===v.firstPreservedHash&&v.firstHash!==v.secondHash&&v.eventCount===trace.length,"pixel and lifecycle accounting");
  return {archivedRecordsChecked:1,run,clientVersion:v.clientVersion,bufferBytes:v.bufferBytes,pixelRanges:[v.offsetA,v.offsetB],bytesPerRange:v.pixelBytes,completeGuards:v.completeGuards,clearCommands:v.clears,readCommands:v.readCommands,fencesCreated:v.fencesCreated,fencesSignaled:v.fencesSignaled,fencesDeleted:v.fencesDeleted,maps:v.maps,unmaps:v.unmaps,exactPixelComparisons:readbacks,guardByteComparisons:guardBytes,distinctChecksums:2,firstRangePreserved:true,bufferDeleted:true,observedEvents:v.eventCount,incompleteFramebufferRejected:false,incompleteClearErrorTested:false,physicalGpuVerified:false,physicalGpuPerformanceVerified:false,gameRendererTested:false,nativeArm64RuntimeVerified:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkEglPixelPackArchiveNegatives(r,prior){
  let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x));const at=(x,path)=>path.reduce((v,k)=>v[k],x);
  const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyEglPixelPackArchive(copy,prior)}catch(e){err=e}if(!err?.message.startsWith("EGL PIXEL PACK: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
  const walk=(v,path)=>{
    if(v===null||typeof v!=="object")return;
    if(Array.isArray(v)){
      trial(path,a=>a.push(null));
      for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}
    }else{
      trial(path,a=>a.unexpectedRawField=1);
      for(const k of Object.keys(v))trial(path,a=>delete a[k]);
    }
    for(const [k,x] of Object.entries(v)){
      if(x!==null&&typeof x==="object")walk(x,[...path,k]);
      else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});
    }
  };walk(r,[]);return rejected;
}

const eglPixelPackRecord=JSON.parse(readFileSync(new URL("./evidence/47613892970.json",import.meta.url),"utf8"));
const eglPixelPackArchive=verifyEglPixelPackArchive(eglPixelPackRecord,nativeSeqpacketRecord);
const eglPixelPackNegatives=checkEglPixelPackArchiveNegatives(eglPixelPackRecord,nativeSeqpacketRecord);

// Batch 46: observed ES3 VAO captured bindings and indexed A/B/A draws.
function verifyEglVertexArrayArchive(r,prior){
  const assert=(ok,msg)=>{if(!ok)throw Error("EGL VERTEX ARRAY: "+msg)};
  const equal=(x,y,p)=>{
    if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
    assert(Array.isArray(x)===Array.isArray(y),p);
    const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();
    assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
    for(const k of yk)equal(x[k],y[k],p+"."+k);
  };
  const fields=(ks,v)=>Object.fromEntries(ks.split(" ").map(k=>[k,v]));
  const sourceRevision="6fa4141357d2359191e804495d241246b19289ab",run=47614772513;
  const envKeys=["libpulseRepair","emulatorProvisionExitCode","runtimeDiagnostic","emulatorVersion","accelerationUsable","publicSdkInventory","guestIdentity"];
  assert(prior.run===47613892970&&prior.aggregate.guestIdentity.abi==="x86_64","reference archive");
  const env=Object.fromEntries(envKeys.map(k=>[k,prior.aggregate[k]]));
  const hash=g=>{let h=2166136261;for(let y=0;y<8;y++)for(let x=0;x<8;x++){const hit=g===2?y>=4:x<4;for(let c=0;c<4;c++){const b=c===3||hit&&c===g-1?255:0;h=Math.imul(h^b,16777619)>>>0;}}return h;};
  const observed={eglError:12288,glError:0,eglMajor:1,eglMinor:4,clientVersion:3,identityVerified:1,configVerified:1,currentVerified:1,width:8,height:8,programLinked:1,vaosCreated:2,buffersAllocated:4,vertexBytesUploaded:128,indexBytesUploaded:32,vaoSetups:2,defaultElementBindingZero:1,drawStateChecks:3,globalBindingIndependentChecks:3,elementBindingChecks:3,capturedVertexBindingChecks:3,indexOffsetBytes:4,completeGuards:9,clears:3,indexedDraws:3,readCommands:3,firstPixelsMatched:64,firstHash:hash(1),secondPixelsMatched:64,secondHash:hash(2),returnPixelsMatched:64,returnHash:hash(3),vaosDeleted:2,buffersDeleted:4,programDeleted:1,unbound:1,surfaceDestroyed:1,contextDestroyed:1,displayTerminated:1,threadReleased:1,noCurrent:1,eventCount:19};
  const trace=Array.from({length:19},(_,i)=>i+1);
  const expected={run,job:145972300460,sourceRevision,aggregate:{schema:1,evidenceKind:"owned_single_x86_64_app_egl_vertex_array",run:String(run),sourceRevision,
    ...fields("gameApkBuilt gameApkInstalled privateAssetsUsed externalProbeTargets sharedGameplayVerified physicalPhonePairVerified nativeArm64Verified vulkanPresentationVerified physicalDisplayVerified screenshotsRetained incompleteFramebufferRejected incompleteClearErrorTested physicalGpuVerified gameRendererTested rawPixelsRetained rawGlHandlesRetained physicalGpuPerformanceVerified",false),
    ...fields("syntheticApkBuilt syntheticApkInstalled completeTargetGuardsVerified vertexArrayCapturedBindingsVerified vertexArrayIndexedDrawVerified vertexArrayRebindRestorationVerified appResultObserved probeCompleted",true),
    ...env,application:{outcome:"pass",observed,trace},instrumentationResultCode:-1,outcome:"egl_vertex_array_captured_bindings_and_indexed_draw_restore_verified"},
    oracleSelfTest:{negativeControlsRejected:127,...fields("oracleSelfTestPassed completeTargetsRequired independentCapturedVertexBindingsRequired separateElementBindingsRequired indexedDrawRebindRequired exactPixelDigestsRequired cleanupRequired partialNotPromoted",true)},
    inventorySelfTest:{...fields("inventoryOraclePassed noBundledRetry incompletePackageRejected missingPackageFailureStops initialDataLayoutOraclePassed missingOrAmbiguousDataRejected",true),rawSdkOutputRetained:false}};
  equal(r,expected,"record");
  const v=r.aggregate.application.observed, pixels=v.width*v.height,readbacks=v.firstPixelsMatched+v.secondPixelsMatched+v.returnPixelsMatched;
  assert(v.vaosCreated===v.vaosDeleted&&v.buffersAllocated===v.buffersDeleted&&v.vaoSetups===v.vaosCreated&&v.buffersAllocated===2*v.vaosCreated&&v.vertexBytesUploaded===v.vaoSetups*8*2*4&&v.indexBytesUploaded===v.vaoSetups*8*2&&v.indexOffsetBytes===2*2&&v.drawStateChecks===v.indexedDraws&&v.globalBindingIndependentChecks===v.indexedDraws&&v.elementBindingChecks===v.indexedDraws&&v.capturedVertexBindingChecks===v.indexedDraws&&v.completeGuards===v.clears+v.indexedDraws+v.readCommands&&readbacks===pixels*v.readCommands&&new Set([v.firstHash,v.secondHash,v.returnHash]).size===3&&v.eventCount===trace.length,"indexed draw accounting");
  return {archivedRecordsChecked:1,run,clientVersion:v.clientVersion,vaosCreated:v.vaosCreated,vaosDeleted:v.vaosDeleted,buffersAllocated:v.buffersAllocated,buffersDeleted:v.buffersDeleted,uploadedBytes:v.vertexBytesUploaded+v.indexBytesUploaded,indexOffsetBytes:v.indexOffsetBytes,drawStateChecks:v.drawStateChecks,globalBindingIndependentChecks:v.globalBindingIndependentChecks,capturedVertexBindingChecks:v.capturedVertexBindingChecks,elementBindingChecks:v.elementBindingChecks,completeGuards:v.completeGuards,indexedDraws:v.indexedDraws,exactPixelComparisons:readbacks,distinctChecksums:3,originalVaoRestored:true,programDeleted:true,observedEvents:v.eventCount,incompleteFramebufferRejected:false,incompleteClearErrorTested:false,physicalGpuVerified:false,physicalGpuPerformanceVerified:false,gameRendererTested:false,nativeArm64RuntimeVerified:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkEglVertexArrayArchiveNegatives(r,prior){
  let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x));const at=(x,path)=>path.reduce((v,k)=>v[k],x);
  const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyEglVertexArrayArchive(copy,prior)}catch(e){err=e}if(!err?.message.startsWith("EGL VERTEX ARRAY: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
  const walk=(v,path)=>{
    if(v===null||typeof v!=="object")return;
    if(Array.isArray(v)){
      trial(path,a=>a.push(null));
      for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}
    }else{
      trial(path,a=>a.unexpectedRawField=1);
      for(const k of Object.keys(v))trial(path,a=>delete a[k]);
    }
    for(const [k,x] of Object.entries(v)){
      if(x!==null&&typeof x==="object")walk(x,[...path,k]);
      else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});
    }
  };walk(r,[]);return rejected;
}

const eglVertexArrayRecord=JSON.parse(readFileSync(new URL("./evidence/47614772513.json",import.meta.url),"utf8"));
const eglVertexArrayArchive=verifyEglVertexArrayArchive(eglVertexArrayRecord,eglPixelPackRecord);
const eglVertexArrayNegatives=checkEglVertexArrayArchiveNegatives(eglVertexArrayRecord,eglPixelPackRecord);

// Batch 47: observed ES3 uniform layout, indexed ranges and isolated update.
function verifyEglUniformRangeArchive(r,prior){
  const assert=(ok,msg)=>{if(!ok)throw Error("EGL UNIFORM RANGE: "+msg)};
  const equal=(x,y,p)=>{
    if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
    assert(Array.isArray(x)===Array.isArray(y),p);
    const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();
    assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
    for(const k of yk)equal(x[k],y[k],p+"."+k);
  };
  const fields=(ks,v)=>Object.fromEntries(ks.split(" ").map(k=>[k,v]));
  const sourceRevision="914f0238bbe2c601a299d2dd1d56090f415f28fe",run=47615606348;
  const envKeys=["libpulseRepair","emulatorProvisionExitCode","runtimeDiagnostic","emulatorVersion","accelerationUsable","publicSdkInventory","guestIdentity"];
  assert(prior.run===47614772513&&prior.aggregate.guestIdentity.abi==="x86_64","reference archive");
  const env=Object.fromEntries(envKeys.map(k=>[k,prior.aggregate[k]]));
  const hash=g=>{let h=2166136261;for(let y=0;y<8;y++)for(let x=0;x<8;x++){const c=x<4?(g===1?[255,0,0,255]:g===2?[0,0,255,255]:[255,255,0,255]):(g===1?[0,255,0,255]:[255,255,255,255]);for(const b of c)h=Math.imul(h^b,16777619)>>>0;}return h;};
  const observed={eglError:12288,glError:0,eglMajor:1,eglMinor:4,clientVersion:3,identityVerified:1,configVerified:1,currentVerified:1,width:8,height:8,programLinked:1,uniformBlockBytes:32,uniformMembers:2,leftOffset:0,rightOffset:16,memberLayoutVerified:1,fragmentBlockVerified:1,offsetAlignment:1,rangeAOffset:4096,rangeBOffset:8192,bufferBytes:8224,initialUploadBytes:8224,buffersAllocated:1,vaosCreated:1,rangeBindings:2,blockRemaps:3,blockBindingChecks:4,indexedRangeChecks:8,genericUnboundChecks:4,subDataUpdates:1,subDataBytes:16,completeGuards:12,clears:4,draws:4,readCommands:4,firstPixelsMatched:64,firstHash:hash(1),secondPixelsMatched:64,secondHash:hash(2),updatedPixelsMatched:64,updatedHash:hash(3),returnPixelsMatched:64,returnHash:hash(1),rangeBindingsCleared:2,bufferDeleted:1,vaoDeleted:1,programDeleted:1,unbound:1,surfaceDestroyed:1,contextDestroyed:1,displayTerminated:1,threadReleased:1,noCurrent:1,eventCount:19};
  const trace=Array.from({length:19},(_,i)=>i+1);
  const expected={run,job:145974930833,sourceRevision,aggregate:{schema:1,evidenceKind:"owned_single_x86_64_app_egl_uniform_range",run:String(run),sourceRevision,
    ...fields("gameApkBuilt gameApkInstalled privateAssetsUsed externalProbeTargets sharedGameplayVerified physicalPhonePairVerified nativeArm64Verified vulkanPresentationVerified physicalDisplayVerified screenshotsRetained incompleteFramebufferRejected incompleteClearErrorTested physicalGpuVerified gameRendererTested rawPixelsRetained rawGlHandlesRetained physicalGpuPerformanceVerified",false),
    ...fields("syntheticApkBuilt syntheticApkInstalled completeTargetGuardsVerified uniformBlockLayoutVerified uniformRangeBindingVerified uniformRangePartialUpdateVerified appResultObserved probeCompleted",true),
    ...env,application:{outcome:"pass",observed,trace},instrumentationResultCode:-1,outcome:"egl_uniform_range_reflection_indexed_binding_and_update_verified"},
    oracleSelfTest:{negativeControlsRejected:151,...fields("oracleSelfTestPassed completeTargetsRequired std140ReflectionRequired alignedIndexedRangesRequired partialUpdateAndOriginalRangeRequired exactPixelDigestsRequired cleanupRequired partialNotPromoted",true)},
    inventorySelfTest:{...fields("inventoryOraclePassed noBundledRetry incompletePackageRejected missingPackageFailureStops initialDataLayoutOraclePassed missingOrAmbiguousDataRejected",true),rawSdkOutputRetained:false}};
  equal(r,expected,"record");
  const v=r.aggregate.application.observed,pixels=v.width*v.height,readbacks=v.firstPixelsMatched+v.secondPixelsMatched+v.updatedPixelsMatched+v.returnPixelsMatched;
  assert(v.offsetAlignment>0&&v.rangeAOffset%v.offsetAlignment===0&&v.rangeBOffset%v.offsetAlignment===0&&v.rangeAOffset+v.uniformBlockBytes<=v.rangeBOffset&&v.rangeBOffset+v.uniformBlockBytes===v.bufferBytes&&v.initialUploadBytes===v.bufferBytes&&v.uniformBlockBytes===v.uniformMembers*16&&v.leftOffset===0&&v.rightOffset===16&&v.subDataBytes===v.rightOffset&&v.rangeBindings===v.rangeBindingsCleared&&v.indexedRangeChecks===v.rangeBindings*v.draws&&v.blockBindingChecks===v.draws&&v.genericUnboundChecks===v.draws&&v.blockRemaps===v.draws-v.subDataUpdates&&v.completeGuards===v.clears+v.draws+v.readCommands&&readbacks===pixels*v.readCommands&&v.firstHash===v.returnHash&&new Set([v.firstHash,v.secondHash,v.updatedHash]).size===3&&v.eventCount===trace.length,"uniform layout, range and draw accounting");
  return {archivedRecordsChecked:1,run,clientVersion:v.clientVersion,uniformBlockBytes:v.uniformBlockBytes,uniformMembers:v.uniformMembers,memberOffsets:[v.leftOffset,v.rightOffset],observedOffsetAlignment:v.offsetAlignment,rangeOffsets:[v.rangeAOffset,v.rangeBOffset],bufferBytes:v.bufferBytes,rangeBindings:v.rangeBindings,blockRemaps:v.blockRemaps,indexedRangeChecks:v.indexedRangeChecks,genericUnboundChecks:v.genericUnboundChecks,blockBindingChecks:v.blockBindingChecks,partialUpdateBytes:v.subDataBytes,completeGuards:v.completeGuards,draws:v.draws,exactPixelComparisons:readbacks,distinctChecksums:3,originalRangePreserved:true,rangeBindingsCleared:v.rangeBindingsCleared,bufferDeleted:true,observedEvents:v.eventCount,incompleteFramebufferRejected:false,incompleteClearErrorTested:false,physicalGpuVerified:false,physicalGpuPerformanceVerified:false,gameRendererTested:false,nativeArm64RuntimeVerified:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkEglUniformRangeArchiveNegatives(r,prior){
  let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x));const at=(x,path)=>path.reduce((v,k)=>v[k],x);
  const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyEglUniformRangeArchive(copy,prior)}catch(e){err=e}if(!err?.message.startsWith("EGL UNIFORM RANGE: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
  const walk=(v,path)=>{
    if(v===null||typeof v!=="object")return;
    if(Array.isArray(v)){
      trial(path,a=>a.push(null));
      for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}
    }else{
      trial(path,a=>a.unexpectedRawField=1);
      for(const k of Object.keys(v))trial(path,a=>delete a[k]);
    }
    for(const [k,x] of Object.entries(v)){
      if(x!==null&&typeof x==="object")walk(x,[...path,k]);
      else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});
    }
  };walk(r,[]);return rejected;
}

const eglUniformRangeRecord=JSON.parse(readFileSync(new URL("./evidence/47615606348.json",import.meta.url),"utf8"));
const eglUniformRangeArchive=verifyEglUniformRangeArchive(eglUniformRangeRecord,eglVertexArrayRecord);
const eglUniformRangeNegatives=checkEglUniformRangeArchiveNegatives(eglUniformRangeRecord,eglVertexArrayRecord);

// Batch 48: observed ARM64-only app JNI through translation on x86_64.
function verifyArmAppBridgeArchive(r,prior,ndk){
  const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP BRIDGE: "+msg)};
  const equal=(x,y,p)=>{
    if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
    assert(Array.isArray(x)===Array.isArray(y),p);
    const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();
    assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
    for(const k of yk)equal(x[k],y[k],p+"."+k);
  };
  const fields=(ks,v)=>Object.fromEntries(ks.split(" ").map(k=>[k,v]));
  const sourceRevision="5eecf48f6fd1b01205eeaa0003da1cd1fb37f62c",run=47616442203;
  const envKeys=["libpulseRepair","emulatorProvisionExitCode","runtimeDiagnostic","emulatorVersion","accelerationUsable","publicSdkInventory","guestIdentity"];
  assert(prior.run===47615606348&&prior.aggregate.guestIdentity.abi==="x86_64"&&ndk.run===47613230851,"reference archives");
  const env=Object.fromEntries(envKeys.map(k=>[k,prior.aggregate[k]]));
  const checksum=seed=>{let x=seed>>>0;for(let i=0;i<4096;i++){x^=x<<13;x^=x>>>17;x^=x<<5;x>>>=0;}return x};
  const host=checksum(0x12345678),guest=checksum(0x87654321);
  const native={machine:183,pointerBytes:8,uidMatches:1,pidMatches:1,tidMatches:1,cpuIterations:4096,hostChecksum:host,guestChecksum:guest,callbackResolved:1,firstCallbackReturn:host+17,secondCallbackReturn:guest+34,nativeCallerRetained:1,eventCount:7};
  const trace=Array.from({length:7},(_,i)=>i+1);
  const expected={run,job:145977537317,sourceRevision,aggregate:{schema:1,evidenceKind:"owned_single_x86_64_app_translated_arm64_jni",run:String(run),sourceRevision,
    ...fields("gameApkBuilt gameApkInstalled privateAssetsUsed externalProbeTargets sharedGameplayVerified physicalPhonePairVerified nativeArm64Verified vulkanPresentationVerified physicalDisplayVerified screenshotsRetained concurrentNativeCallbacksVerified nativeArmGuestBootVerified translationPerformanceVerified gameNativeLibraryTested rawThreadIdsRetained rawProcessIdsRetained",false),
    ...fields("syntheticApkBuilt syntheticApkInstalled translatedArm64AppCpuVerified translatedArm64JniCallbackVerified translatedArm64AppCallerVerified translationAdvertisementVerified arm64InstallAttempted installedArm64AbiSelected appResultObserved probeCompleted",true),
    ...env,ndkInventory:ndk.aggregate.ndkInventory,
    packageIdentity:{elfMachine:183,elfClassBits:64,elfType:3,nativeLibraryEntries:1,librarySha256:"19b5c8d617d47fc790c71bc68aa5158e387ebacc6a7327385c5f5001a1d884bf",apkSha256:"facd18cdadeb63e1c1e7ba018272d5796629fab575300241ce9ba9d305300b30"},
    translationAdmission:{arm64AbiAdvertised:true,bridgeMatchesExpected:true},installExitCode:0,installSuccessMarker:true,packageAbiQueryExitCode:0,
    application:{outcome:"pass",phase:"complete",failureClass:"none",identityVerified:true,libraryLoaded:true,javaCallerRetained:true,callbacksVerified:true,callbackCount:2,appPrimaryAbiCode:62,appUnameCode:62,native,trace},
    instrumentationResultCode:-1,outcome:"arm64_app_jni_cpu_and_callback_via_translation_verified"},
    oracleSelfTest:{negativeControlsRejected:63,...fields("oracleSelfTestPassed x86GuestAndBridgeAdvertisementRequired arm64PackageSelectionRequired arm64MachineRequired uidPidTidRequired cpuAndCallbackOracleRequired partialNotPromoted",true)},
    inventorySelfTest:{...fields("inventoryOraclePassed noBundledRetry incompletePackageRejected missingPackageFailureStops initialDataLayoutOraclePassed missingOrAmbiguousDataRejected",true),rawSdkOutputRetained:false}};
  equal(r,expected,"record");
  const a=r.aggregate.application,v=a.native;
  assert(v.machine===r.aggregate.packageIdentity.elfMachine&&v.machine!==a.appPrimaryAbiCode&&a.appPrimaryAbiCode===62&&a.appUnameCode===62&&v.pointerBytes===r.aggregate.packageIdentity.elfClassBits/8&&v.uidMatches+v.pidMatches+v.tidMatches===3&&v.hostChecksum===host&&v.guestChecksum===guest&&v.firstCallbackReturn===host+17&&v.secondCallbackReturn===guest+34&&a.callbackCount===2&&v.eventCount===trace.length,"translated ABI and callback accounting");
  return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",appPrimaryAbiCode:a.appPrimaryAbiCode,appUnameCode:a.appUnameCode,libraryElfMachine:v.machine,installedArm64AbiSelected:true,libraryLoaded:true,uidPidTidMatches:true,arithmeticSeeds:2,iterationsPerSeed:v.cpuIterations,totalIterations:v.cpuIterations*2,checksums:[v.hostChecksum,v.guestChecksum],callbackCount:a.callbackCount,callbackReturns:[v.firstCallbackReturn,v.secondCallbackReturn],callerRetained:true,observedEvents:v.eventCount,translatedArm64AppCpuVerified:true,translatedArm64JniCallbackVerified:true,nativeArm64RuntimeVerified:false,nativeArmGuestBootVerified:false,translationPerformanceVerified:false,gameNativeLibraryTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppBridgeArchiveNegatives(r,prior,ndk){
  let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x));const at=(x,path)=>path.reduce((v,k)=>v[k],x);
  const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyArmAppBridgeArchive(copy,prior,ndk)}catch(e){err=e}if(!err?.message.startsWith("ARM APP BRIDGE: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
  const walk=(v,path)=>{
    if(v===null||typeof v!=="object")return;
    if(Array.isArray(v)){
      trial(path,a=>a.push(null));
      for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}
    }else{
      trial(path,a=>a.unexpectedRawField=1);
      for(const k of Object.keys(v))trial(path,a=>delete a[k]);
    }
    for(const [k,x] of Object.entries(v)){
      if(x!==null&&typeof x==="object")walk(x,[...path,k]);
      else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});
    }
  };walk(r,[]);return rejected;
}

const armAppBridgeRecord=JSON.parse(readFileSync(new URL("./evidence/47616442203.json",import.meta.url),"utf8"));
const armAppBridgeArchive=verifyArmAppBridgeArchive(armAppBridgeRecord,eglUniformRangeRecord,nativeSeqpacketRecord);
const armAppBridgeNegatives=checkArmAppBridgeArchiveNegatives(armAppBridgeRecord,eglUniformRangeRecord,nativeSeqpacketRecord);

// Batch 49: observed ARM64-only app offscreen Vulkan through translation on x86_64.
function verifyArmAppVulkanArchive(r,prior){
  const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP VULKAN: "+msg)};
  const equal=(x,y,p)=>{
    if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
    assert(Array.isArray(x)===Array.isArray(y),p);
    const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();
    assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
    for(const k of yk)equal(x[k],y[k],p+"."+k);
  };
  const fields=(ks,v)=>Object.fromEntries(ks.split(" ").map(k=>[k,v]));
  const sourceRevision="67a166d8fbd2bdebb83f643563ff1f72930ac5ed",run=47617251313;
  const envKeys=["libpulseRepair","emulatorProvisionExitCode","runtimeDiagnostic","emulatorVersion","accelerationUsable","publicSdkInventory","ndkInventory","guestIdentity","translationAdmission","installExitCode","installSuccessMarker","packageAbiQueryExitCode"];
  assert(prior.run===47616442203&&prior.aggregate.guestIdentity.abi==="x86_64"&&prior.aggregate.packageIdentity.elfMachine===183,"reference archive");
  const env=Object.fromEntries(envKeys.map(k=>[k,prior.aggregate[k]]));
  env.publicSdkInventory={...env.publicSdkInventory,availableGiBAtStart:83};
  const checksum=seed=>{let x=seed>>>0;for(let i=0;i<4096;i++){x^=x<<13;x^=x>>>17;x^=x<<5;x>>>=0;}return x};
  const draw=role=>({role,stage:"pixel_oracle_pass",returnCode:0,vkResult:0,apiVersion:4206592,width:32,height:32,trianglePixels:288,clearPixels:736,otherPixels:0,centerMatches:true,cornersClear:true,drawReadbackVerified:true,unresolvedSubmit:false});
  const expected={run,job:145980098269,sourceRevision,aggregate:{schema:1,evidenceKind:"owned_single_x86_64_app_translated_arm64_vulkan",run:String(run),sourceRevision,
    ...fields("gameApkBuilt gameApkInstalled privateAssetsUsed externalProbeTargets sharedGameplayVerified physicalPhonePairVerified nativeArm64Verified vulkanPresentationVerified physicalDisplayVerified screenshotsRetained windowPresentationVerified nativeArmGuestBootVerified translationPerformanceVerified gameRendererTested rawThreadIdsRetained rawProcessIdsRetained rawPixelsRetained",false),
    ...fields("syntheticApkBuilt syntheticApkInstalled translatedArm64VulkanAppCpuVerified translatedArm64VulkanReadbackVerified translatedArm64VulkanCallerVerified translationAdvertisementVerified arm64InstallAttempted installedArm64AbiSelected appResultObserved probeCompleted",true),
    ...env,drawSourceBlobs:{"triangle.c":"841f3a06eb50f3078dbb9a27ef656dad5ecda853","triangle.vert":"ee6204683c6b35830330049f6c28f1fbaa7f34e5","triangle.frag":"050cead4de398ec67c22516722e6498de2668942"},
    packageIdentity:{elfMachine:183,elfClassBits:64,elfType:3,nativeLibraryEntries:1,librarySha256:"48a259fe2456ba0d56489cc0adb022878bd8575528f0cb140db1e228ea3eac2e",apkSha256:"67697133157c0b32bd710db3d0a11ba122488eb502b57d3940e1ea132f66a515"},
    application:{boundary:"complete",outcome:"pass",primaryAbi:"x86_64",kernelArch:"x86_64",nativeMachine:183,pointerBytes:8,cpuIterations:4096,cpuHostChecksum:checksum(0x12345678),cpuGuestChecksum:checksum(0x87654321),...fields("appUidVerified process64Bit libraryLoaded nativeUidMatches nativePidMatches nativeTidMatches javaCallerRetained cpuVerified",true),draws:[draw("host"),draw("guest")]},
    instrumentationResultCode:-1,outcome:"arm64_app_offscreen_vulkan_via_translation_verified"},
    oracleSelfTest:{negativeControlsRejected:103,...fields("oracleSelfTestPassed sourcePinsVerified x86GuestAndBridgeAdvertisementRequired arm64PackageSelectionRequired arm64CpuAndIdentityRequired twoDrawReadbacksRequired failedFirstDrawStopsSecond partialNotPromoted",true)},
    inventorySelfTest:{...fields("inventoryOraclePassed noBundledRetry incompletePackageRejected missingPackageFailureStops initialDataLayoutOraclePassed missingOrAmbiguousDataRejected",true),rawSdkOutputRetained:false}};
  equal(r,expected,"record");
  const a=r.aggregate.application,ds=a.draws;
  const sum=k=>ds.reduce((s,d)=>s+d[k],0),pixels=ds.reduce((s,d)=>s+d.width*d.height,0);
  assert(a.nativeMachine===r.aggregate.packageIdentity.elfMachine&&a.pointerBytes*8===r.aggregate.packageIdentity.elfClassBits&&a.primaryAbi==="x86_64"&&a.kernelArch==="x86_64"&&ds.every(d=>d.trianglePixels+d.clearPixels+d.otherPixels===d.width*d.height&&d.otherPixels===0&&d.centerMatches&&d.cornersClear&&!d.unresolvedSubmit&&d.vkResult===0)&&sum("trianglePixels")+sum("clearPixels")===pixels&&pixels===2048,"translated ABI and readback accounting");
  return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:a.nativeMachine,installedArm64AbiSelected:true,uidPidTidMatches:true,cpuIterationsPerSeed:a.cpuIterations,arithmeticSeeds:2,draws:ds.length,apiVersion:ds[0].apiVersion,classifiedPixels:pixels,trianglePixels:sum("trianglePixels"),clearPixels:sum("clearPixels"),otherPixels:sum("otherPixels"),centersMatched:ds.filter(d=>d.centerMatches).length,cornersClear:ds.filter(d=>d.cornersClear).length,unresolvedSubmissions:ds.filter(d=>d.unresolvedSubmit).length,callerRetained:true,translatedArm64VulkanReadbackVerified:true,exactSpatialEqualityVerified:false,physicalGpuVerified:false,nativeArm64RuntimeVerified:false,windowPresentationVerified:false,translationPerformanceVerified:false,gameRendererTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppVulkanArchiveNegatives(r,prior){
  let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x));const at=(x,path)=>path.reduce((v,k)=>v[k],x);
  const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyArmAppVulkanArchive(copy,prior)}catch(e){err=e}if(!err?.message.startsWith("ARM APP VULKAN: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
  const walk=(v,path)=>{
    if(v===null||typeof v!=="object")return;
    if(Array.isArray(v)){
      trial(path,a=>a.push(null));
      for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}
    }else{
      trial(path,a=>a.unexpectedRawField=1);
      for(const k of Object.keys(v))trial(path,a=>delete a[k]);
    }
    for(const [k,x] of Object.entries(v)){
      if(x!==null&&typeof x==="object")walk(x,[...path,k]);
      else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});
    }
  };walk(r,[]);return rejected;
}

const armAppVulkanRecord=JSON.parse(readFileSync(new URL("./evidence/47617251313.json",import.meta.url),"utf8"));
const armAppVulkanArchive=verifyArmAppVulkanArchive(armAppVulkanRecord,armAppBridgeRecord);
const armAppVulkanNegatives=checkArmAppVulkanArchiveNegatives(armAppVulkanRecord,armAppBridgeRecord);

// Batch 50: observed ARM64-only app WSI/composed frames through translation on x86_64.
function verifyArmAppPresentArchive(r,prior){
  const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP PRESENT: "+msg)};
  const equal=(x,y,p)=>{
    if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
    assert(Array.isArray(x)===Array.isArray(y),p);
    const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();
    assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
    for(const k of yk)equal(x[k],y[k],p+"."+k);
  };
  const fields=(ks,v)=>Object.fromEntries(ks.split(" ").map(k=>[k,v]));
  const sourceRevision="3306cde2a8491838c9d85cb6bc996618fc9b63e0",run=47618053231;
  const envKeys=["libpulseRepair","emulatorProvisionExitCode","runtimeDiagnostic","emulatorVersion","accelerationUsable","publicSdkInventory","ndkInventory","guestIdentity","translationAdmission","installExitCode","installSuccessMarker","packageAbiQueryExitCode"];
  assert(prior.run===47617251313&&prior.aggregate.guestIdentity.abi==="x86_64"&&prior.aggregate.packageIdentity.elfMachine===183,"reference archive");
  const env=Object.fromEntries(envKeys.map(k=>[k,prior.aggregate[k]]));
  env.publicSdkInventory={...env.publicSdkInventory,availableGiBAtStart:87};
  const init={stage:"ready",vkResult:0,nativeMachine:183,pointerBytes:8,windowWidth:912,windowHeight:1752,extentWidth:912,extentHeight:1752,apiVersion:4206592,format:37,colorSpace:0,compositeAlpha:8,imageCount:4,...fields("ready nativeUidMatches nativePidMatches nativeTidMatches windowOwned graphicsPresentQueue fifo",true)};
  const frame=(ordinal,index,samples,ms)=>({frame:ordinal,stage:"complete",imageIndex:index,...fields("vkResult acquireResult submitResult presentResult perSwapchainResult submitFenceResult otherPalettePoints",0),...fields("commandsRecorded presentPathComplete displayVerified stableSurface",true),displaySamples:samples,displayMatchPoints:36,postNativeReturnToObservedMs:ms});
  const expected={run,job:145982619929,sourceRevision,aggregate:{schema:1,evidenceKind:"owned_single_x86_64_app_translated_arm64_vulkan_swapchain",run:String(run),sourceRevision,
    ...fields("gameApkBuilt gameApkInstalled privateAssetsUsed externalProbeTargets sharedGameplayVerified physicalPhonePairVerified nativeArm64Verified physicalDisplayVerified screenshotsRetained activityRecreationAttempted presentResourceTeardownVerified nativeArmGuestBootVerified translationPerformanceVerified gameRendererTested rawThreadIdsRetained rawProcessIdsRetained",false),
    ...fields("syntheticApkBuilt syntheticApkInstalled swapchainReady vulkanPresentationVerified translatedArm64VulkanPresentationVerified translationAdvertisementVerified arm64InstallAttempted installedArm64AbiSelected appResultObserved probeCompleted",true),
    presentPathFrames:2,composedFrames:2,...env,
    packageIdentity:{elfMachine:183,elfClassBits:64,elfType:3,nativeLibraryEntries:1,librarySha256:"687e40b4ff7465a2c1a917ca72337e8a99760bd99d4547bb7b41b2f7e87bf2c3",apkSha256:"737f1878f627d4bc0ef61a7bd42d6e967c1ea1fc96e59df467939ba8f9d08cad"},
    application:{boundary:"complete",outcome:"pass",primaryAbi:"x86_64",kernelArch:"x86_64",viewWidth:912,viewHeight:1752,initialSurfaceChanges:1,nativeInit:init,frames:[frame(1,0,2,450),frame(2,1,1,60)],...fields("appUidVerified process64Bit libraryLoaded stableInitialSurface sameSurfaceBothFrames javaCallerRetained",true)},
    instrumentationResultCode:-1,outcome:"arm64_app_vulkan_swapchain_composed_frames_via_translation_verified"},
    oracleSelfTest:{negativeControlsRejected:44,...fields("oracleSelfTestPassed presentWithoutDisplayNotPromoted arm64MachineAndCallerRequired x86GuestAndBridgeAdvertisementRequired arm64PackageSelectionRequired",true)},
    inventorySelfTest:{...fields("inventoryOraclePassed noBundledRetry incompletePackageRejected missingPackageFailureStops initialDataLayoutOraclePassed missingOrAmbiguousDataRejected",true),rawSdkOutputRetained:false}};
  equal(r,expected,"record");
  const a=r.aggregate.application,v=a.nativeInit,fs=a.frames,sum=k=>fs.reduce((s,f)=>s+f[k],0);
  assert(v.nativeMachine===r.aggregate.packageIdentity.elfMachine&&v.pointerBytes*8===r.aggregate.packageIdentity.elfClassBits&&a.primaryAbi==="x86_64"&&a.kernelArch==="x86_64"&&v.windowWidth===v.extentWidth&&v.windowHeight===v.extentHeight&&v.extentWidth===a.viewWidth&&v.extentHeight===a.viewHeight&&fs.length===r.aggregate.composedFrames&&fs.length===r.aggregate.presentPathFrames&&fs.every((f,i)=>f.frame===i+1&&f.imageIndex>=0&&f.imageIndex<v.imageCount&&["vkResult","acquireResult","submitResult","presentResult","perSwapchainResult","submitFenceResult"].every(k=>f[k]===0)&&f.displayVerified&&f.stableSurface&&f.displayMatchPoints===4*9&&f.otherPalettePoints===0)&&sum("displayMatchPoints")===72,"translated WSI and composed observation accounting");
  return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:v.nativeMachine,installedArm64AbiSelected:true,uidPidTidMatches:true,apiVersion:v.apiVersion,surfaceWidth:v.extentWidth,surfaceHeight:v.extentHeight,swapchainImageCount:v.imageCount,format:v.format,compositeAlpha:v.compositeAlpha,fifo:v.fifo,presentPathFrames:fs.length,composedFrames:fs.length,matchingSamplePoints:sum("displayMatchPoints"),otherPalettePoints:sum("otherPalettePoints"),displaySamples:sum("displaySamples"),postNativeReturnObservationMs:fs.map(f=>f.postNativeReturnToObservedMs),acquiredImageIndices:fs.map(f=>f.imageIndex),sameSurface:true,callerRetained:true,translatedArm64VulkanPresentationVerified:true,physicalGpuVerified:false,physicalDisplayVerified:false,nativeArm64RuntimeVerified:false,presentResourceTeardownVerified:false,translationPerformanceVerified:false,gameRendererTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppPresentArchiveNegatives(r,prior){
  let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x));const at=(x,path)=>path.reduce((v,k)=>v[k],x);
  const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyArmAppPresentArchive(copy,prior)}catch(e){err=e}if(!err?.message.startsWith("ARM APP PRESENT: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
  const walk=(v,path)=>{
    if(v===null||typeof v!=="object")return;
    if(Array.isArray(v)){
      trial(path,a=>a.push(null));
      for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}
    }else{
      trial(path,a=>a.unexpectedRawField=1);
      for(const k of Object.keys(v))trial(path,a=>delete a[k]);
    }
    for(const [k,x] of Object.entries(v)){
      if(x!==null&&typeof x==="object")walk(x,[...path,k]);
      else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});
    }
  };walk(r,[]);return rejected;
}

const armAppPresentRecord=JSON.parse(readFileSync(new URL("./evidence/47618053231.json",import.meta.url),"utf8"));
const armAppPresentArchive=verifyArmAppPresentArchive(armAppPresentRecord,armAppVulkanRecord);
const armAppPresentNegatives=checkArmAppPresentArchiveNegatives(armAppPresentRecord,armAppVulkanRecord);

// Batch 51: observed ARM64-only app worker attachment and callbacks through translation on x86_64.
function verifyArmAppThreadsArchive(r,prior){
  const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP THREADS: "+msg)};
  const equal=(x,y,p)=>{
    if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
    assert(Array.isArray(x)===Array.isArray(y),p);
    const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();
    assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
    for(const k of yk)equal(x[k],y[k],p+"."+k);
  };
  const fields=(ks,v)=>Object.fromEntries(ks.split(" ").map(k=>[k,v]));
  const sourceRevision="68433553baaa7c14b37aae86c9c165893c9220b3",run=47618888873;
  const envKeys=["libpulseRepair","emulatorProvisionExitCode","runtimeDiagnostic","emulatorVersion","accelerationUsable","publicSdkInventory","ndkInventory","guestIdentity","translationAdmission","installExitCode","installSuccessMarker","packageAbiQueryExitCode"];
  assert(prior.run===47618053231&&prior.aggregate.guestIdentity.abi==="x86_64"&&prior.aggregate.packageIdentity.elfMachine===183,"reference archive");
  const env=Object.fromEntries(envKeys.map(k=>[k,prior.aggregate[k]]));
  env.publicSdkInventory={...env.publicSdkInventory,availableGiBAtStart:83};
  const trace=["identity","library_loaded"],workers=[],callbacks=[];
  for(let g=1;g<=2;g++){
    trace.push("begin_"+g);
    const worker={generation:g,machine:183,pointerBytes:8,...fields("uidMatches pidMatches callerEnvBefore created joined globalDeleted callerEnvAfter",1),workerFlags:255};
    for(let step=1;step<=2;step++){
      const nonce=g*17+step*11,result=g*1000+step*100+nonce*3;
      worker["result"+step]=result;
      callbacks.push({generation:g,step,nonce,result,threadIdentityVerified:true});
      trace.push("callback_"+g+"_"+step);
    }
    workers.push(worker);trace.push("joined_"+g);
  }
  trace.push("caller_retained");
  const expected={run,job:145985223449,sourceRevision,aggregate:{schema:1,evidenceKind:"owned_single_x86_64_app_translated_arm64_jni_threads",run:String(run),sourceRevision,
    ...fields("gameApkBuilt gameApkInstalled privateAssetsUsed externalProbeTargets sharedGameplayVerified physicalPhonePairVerified nativeArm64Verified vulkanPresentationVerified physicalDisplayVerified screenshotsRetained nativeThreadPoolVerified concurrentWorkersVerified globalReferenceGcVerified gameNativeThreadsTested rawThreadIdsRetained rawProcessIdsRetained nativeArmGuestBootVerified translationPerformanceVerified",false),
    ...fields("syntheticApkBuilt syntheticApkInstalled jniWorkerAttachmentVerified jniCallbackIdentityVerified jniWorkerRetirementVerified appResultObserved probeCompleted translationAdvertisementVerified arm64InstallAttempted installedArm64AbiSelected translatedArm64JniWorkerVerified",true),
    ...env,packageIdentity:{elfMachine:183,elfClassBits:64,elfType:3,nativeLibraryEntries:1,librarySha256:"395a80328e07aa637a87a398bb8d52624cfe37be9bb7126715308e64ebb7e79c",apkSha256:"60dbee999791705895db42959d16e2ad47c60cb3b07ff4e1134c655e9a8262f6"},
    application:{outcome:"pass",...fields("identityVerified libraryLoaded distinctWorkers callerRetained",true),unexpected:0,activeGeneration:0,trace,workers,callbacks},
    instrumentationResultCode:-1,outcome:"arm64_app_jni_thread_attach_callback_detach_join_via_translation_verified"},
    oracleSelfTest:{negativeControlsRejected:97,...fields("oracleSelfTestPassed arm64MachineRequired x86GuestAndBridgeAdvertisementRequired arm64PackageSelectionRequired detachedBeforeAndAfterRequired workerThreadIdentityRequired callbackReturnValuesRequired joinBeforeNextGenerationRequired globalReferenceReleaseRequired partialNotPromoted",true)},
    inventorySelfTest:{...fields("inventoryOraclePassed noBundledRetry incompletePackageRejected missingPackageFailureStops initialDataLayoutOraclePassed missingOrAmbiguousDataRejected",true),rawSdkOutputRetained:false}};
  equal(r,expected,"record");
  const a=r.aggregate.application,ws=a.workers,cs=a.callbacks;
  assert(ws.length===2&&cs.length===ws.length*2&&ws.every((w,i)=>w.machine===r.aggregate.packageIdentity.elfMachine&&w.pointerBytes*8===r.aggregate.packageIdentity.elfClassBits&&w.created===1&&w.joined===1&&w.globalDeleted===1&&w.workerFlags===255&&w.result1===cs[2*i].result&&w.result2===cs[2*i+1].result)&&a.trace.indexOf("joined_1")<a.trace.indexOf("begin_2")&&a.trace.length===11&&a.unexpected===0&&a.activeGeneration===0,"translated worker lifecycle accounting");
  return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,workerGenerations:ws.length,workerFlags:ws.map(w=>w.workerFlags),workerCreates:ws.reduce((s,w)=>s+w.created,0),workerJoins:ws.reduce((s,w)=>s+w.joined,0),globalReferenceDeletes:ws.reduce((s,w)=>s+w.globalDeleted,0),callbacks:cs.length,callbackReturns:cs.map(c=>c.result),distinctWorkers:a.distinctWorkers,callerRetained:a.callerRetained,observedEvents:a.trace.length,activeGeneration:a.activeGeneration,unexpected:a.unexpected,translatedArm64JniWorkerVerified:true,nativeArm64RuntimeVerified:false,concurrentWorkersVerified:false,globalReferenceGcVerified:false,translationPerformanceVerified:false,gameNativeThreadsTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppThreadsArchiveNegatives(r,prior){
  let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x));const at=(x,path)=>path.reduce((v,k)=>v[k],x);
  const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyArmAppThreadsArchive(copy,prior)}catch(e){err=e}if(!err?.message.startsWith("ARM APP THREADS: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
  const walk=(v,path)=>{
    if(v===null||typeof v!=="object")return;
    if(Array.isArray(v)){
      trial(path,a=>a.push(null));
      for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}
    }else{
      trial(path,a=>a.unexpectedRawField=1);
      for(const k of Object.keys(v))trial(path,a=>delete a[k]);
    }
    for(const [k,x] of Object.entries(v)){
      if(x!==null&&typeof x==="object")walk(x,[...path,k]);
      else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});
    }
  };walk(r,[]);return rejected;
}

const armAppThreadsRecord=JSON.parse(readFileSync(new URL("./evidence/47618888873.json",import.meta.url),"utf8"));
const armAppThreadsArchive=verifyArmAppThreadsArchive(armAppThreadsRecord,armAppPresentRecord);
const armAppThreadsNegatives=checkArmAppThreadsArchiveNegatives(armAppThreadsRecord,armAppPresentRecord);

// Batch 52: observed ARM64-only app direct ByteBuffer boundaries through translation on x86_64.
function verifyArmAppBufferArchive(r,prior){
  const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP BUFFER: "+msg)};
  const equal=(x,y,p)=>{
    if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
    assert(Array.isArray(x)===Array.isArray(y),p);
    const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();
    assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
    for(const k of yk)equal(x[k],y[k],p+"."+k);
  };
  const fields=(ks,v)=>Object.fromEntries(ks.split(" ").map(k=>[k,v]));
  const sourceRevision="4cb1aac1e45b34af66dc1dd077077588a4e42c14",run=47619742788;
  const envKeys=["libpulseRepair","emulatorProvisionExitCode","runtimeDiagnostic","emulatorVersion","accelerationUsable","publicSdkInventory","ndkInventory","guestIdentity","translationAdmission","installExitCode","installSuccessMarker","packageAbiQueryExitCode"];
  assert(prior.run===47618888873&&prior.aggregate.guestIdentity.abi==="x86_64"&&prior.aggregate.packageIdentity.elfMachine===183,"reference archive");
  const env=Object.fromEntries(envKeys.map(k=>[k,prior.aggregate[k]]));
  const hash=(g,changed)=>{let h=2166136261;for(let i=0;i<257;i++){let b=(g*71+i*13+Math.floor(i/17)*29)&255;if(changed)b^=(g*43+i*7)&255;h=Math.imul(h^b,16777619)>>>0;}return h};
  const cases=[["heap",2,1,-1,0,0],["short",2,2,256,1,0],["readonly",2,3,257,1,1],["first",1,4,257,1,0],["second",2,4,257,1,0]];
  const phases=cases.map(([phase,g,status,capacity,addressPresent,readOnly])=>({phase,native:{machine:183,pointerBytes:8,uidMatches:1,pidMatches:1,tidMatches:1,capacity,addressPresent,readOnly,status,readMatches:status===4?257:0,written:status===4?257:0,hashBefore:status===4?hash(g,false):0,hashAfter:status===4?hash(g,true):0},ownerMatches:1024,heapMatches:phase==="heap"?257:0,javaStateVerified:true}));
  const trace=["identity","library_loaded","owner_initialized",...cases.map(c=>c[0]+"_checked"),"complete"];
  const expected={run,job:145987894398,sourceRevision,aggregate:{schema:1,evidenceKind:"owned_single_x86_64_app_translated_arm64_jni_direct_buffer",run:String(run),sourceRevision,
    ...fields("gameApkBuilt gameApkInstalled privateAssetsUsed externalProbeTargets sharedGameplayVerified physicalPhonePairVerified nativeArm64Verified vulkanPresentationVerified physicalDisplayVerified screenshotsRetained concurrentBufferAccessVerified zeroCopyPerformanceVerified postReturnPointerLifetimeVerified gameNativeBuffersTested rawAddressesRetained rawPayloadRetained nativeArmGuestBootVerified translationPerformanceVerified rawProcessIdsRetained rawThreadIdsRetained",false),
    ...fields("syntheticApkBuilt syntheticApkInstalled jniDirectSliceWriteVerified jniBufferRejectionVerified jniOwnerPreservationVerified appResultObserved probeCompleted translationAdvertisementVerified arm64InstallAttempted installedArm64AbiSelected translatedArm64JniBufferVerified",true),
    ...env,packageIdentity:{elfMachine:183,elfClassBits:64,elfType:3,nativeLibraryEntries:1,librarySha256:"d11a23e7ada2291143d9cb3e8c7374ac3af15dc7275874f2924aa9849260a5c0",apkSha256:"e8e49dc0a34ad07fc2eb59bcf02110ac9d3b3549cdd28f85b61a95c32afe2a38"},
    application:{outcome:"pass",identityVerified:true,libraryLoaded:true,phases,trace},
    instrumentationResultCode:-1,outcome:"arm64_app_jni_direct_slice_bounds_mutation_and_rejection_via_translation_verified"},
    oracleSelfTest:{negativeControlsRejected:205,...fields("oracleSelfTestPassed arm64MachineAndCallerTidRequired x86GuestAndBridgeAdvertisementRequired arm64PackageSelectionRequired nonDirectCapacityReadOnlyRejectionsRequired twoBoundedSliceWritesRequired wholeOwnerAndHeapPreservationRequired fourNativeChecksumsRequired javaStateRetentionRequired partialNotPromoted",true)},
    inventorySelfTest:{...fields("inventoryOraclePassed noBundledRetry incompletePackageRejected missingPackageFailureStops initialDataLayoutOraclePassed missingOrAmbiguousDataRejected",true),rawSdkOutputRetained:false}};
  equal(r,expected,"record");
  const a=r.aggregate.application,ps=a.phases,sum=k=>ps.reduce((s,p)=>s+p.native[k],0);
  const javaBytes=ps.reduce((s,p)=>s+p.ownerMatches+p.heapMatches,0);
  assert(ps.length===5&&ps.every(p=>p.native.machine===r.aggregate.packageIdentity.elfMachine&&p.native.pointerBytes*8===r.aggregate.packageIdentity.elfClassBits&&p.native.uidMatches===1&&p.native.pidMatches===1&&p.native.tidMatches===1&&p.javaStateVerified)&&ps.slice(0,3).every(p=>p.native.readMatches===0&&p.native.written===0&&p.native.hashBefore===0&&p.native.hashAfter===0)&&sum("readMatches")===514&&sum("written")===514&&javaBytes===5*1024+257&&a.trace.length===9,"translated direct-buffer accounting");
  return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,uidPidTidMatches:ps.length,phases:ps.length,rejectedInputs:ps.filter(p=>p.native.status!==4).length,rejectionReadMatches:0,rejectionWrites:0,capacities:ps.map(p=>p.native.capacity),ownerBytes:1024,exactJavaByteComparisons:javaBytes,nativeInputMatches:sum("readMatches"),nativeWrittenBytes:sum("written"),nativeChecksums:ps.slice(3).flatMap(p=>[p.native.hashBefore,p.native.hashAfter]),observedEvents:a.trace.length,translatedArm64JniBufferVerified:true,nativeArm64RuntimeVerified:false,concurrentBufferAccessVerified:false,postReturnPointerLifetimeVerified:false,zeroCopyPerformanceVerified:false,translationPerformanceVerified:false,gameNativeBuffersTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppBufferArchiveNegatives(r,prior){
  let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x));const at=(x,path)=>path.reduce((v,k)=>v[k],x);
  const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyArmAppBufferArchive(copy,prior)}catch(e){err=e}if(!err?.message.startsWith("ARM APP BUFFER: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
  const walk=(v,path)=>{
    if(v===null||typeof v!=="object")return;
    if(Array.isArray(v)){
      trial(path,a=>a.push(null));
      for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}
    }else{
      trial(path,a=>a.unexpectedRawField=1);
      for(const k of Object.keys(v))trial(path,a=>delete a[k]);
    }
    for(const [k,x] of Object.entries(v)){
      if(x!==null&&typeof x==="object")walk(x,[...path,k]);
      else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});
    }
  };walk(r,[]);return rejected;
}

const armAppBufferRecord=JSON.parse(readFileSync(new URL("./evidence/47619742788.json",import.meta.url),"utf8"));
const armAppBufferArchive=verifyArmAppBufferArchive(armAppBufferRecord,armAppThreadsRecord);
const armAppBufferNegatives=checkArmAppBufferArchiveNegatives(armAppBufferRecord,armAppThreadsRecord);
// Batch 53: translated ARM64 AAsset observations, cross-checked against independent x86 asset archive.
function verifyArmAppAssetsArchive(r,prior,nativePrior){
  const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP ASSETS: "+msg)};
  const equal=(x,y,p)=>{
    if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
    assert(Array.isArray(x)===Array.isArray(y),p);
    const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();
    assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
    for(const k of yk)equal(x[k],y[k],p+"."+k);
  };
  const fields=(ks,v)=>Object.fromEntries(ks.split(" ").map(k=>[k,v]));
  const sourceRevision="09fe902258ef9f2c7ba68c62813a453f718f033e",run=47620538543;
  assert(prior.run===47619742788&&prior.aggregate.guestIdentity.abi==="x86_64"&&prior.aggregate.packageIdentity.elfMachine===183,"translated environment reference");
  assert(nativePrior.run===47595718412&&nativePrior.aggregate.packageIdentity.elfMachine===62,"native x86 asset reference");
  const envKeys=["libpulseRepair","emulatorProvisionExitCode","runtimeDiagnostic","emulatorVersion","accelerationUsable","publicSdkInventory","ndkInventory","guestIdentity","translationAdmission","installExitCode","installSuccessMarker","packageAbiQueryExitCode"];
  const env=Object.fromEntries(envKeys.map(k=>[k,prior.aggregate[k]]));
  const old=nativePrior.aggregate.application.phases;
  const windows=[["first",0,257],["set_window",1024,257],["cur_back_window",1152,129],["tail",4023,73],["rewind_window",0,137],["whole_buffer",0,4096]];
  const phases=[1,2].map(g=>({generation:g,javaCallerRetained:true,native:{machine:183,pointerBytes:8,uidMatches:1,pidMatches:1,tidMatches:1,flags:32767,closes:2,seekSet:1024,seekCur:1152,seekEnd:4023,rewind:0,eof:0,tailBytes:73,randomLength:4096,bufferLength:4096},reads:windows.map(([label,offset,length],i)=>({label,offset,length,matches:length,otherBytes:0,sha256:old[g-1].reads[i].sha256}))}));
  const signedAssetInventory=phases.map(p=>({generation:p.generation,method:p.generation===1?0:8,size:4096,sha256:p.reads[5].sha256}));
  equal(signedAssetInventory,nativePrior.aggregate.signedAssetInventory,"signed asset pattern reference");
  const trace=["identity","library_loaded","begin_1","native_complete_1","bytes_verified_1","begin_2","native_complete_2","bytes_verified_2","complete"];
  const expected={run,job:145990403835,sourceRevision,aggregate:{schema:1,evidenceKind:"owned_single_x86_64_app_translated_arm64_native_asset_seek",run:String(run),sourceRevision,
    ...fields("gameApkBuilt gameApkInstalled privateAssetsUsed externalProbeTargets sharedGameplayVerified physicalPhonePairVerified nativeArm64Verified vulkanPresentationVerified physicalDisplayVerified screenshotsRetained assetPerformanceVerified zeroCopyVerified concurrentAssetAccessVerified gameAssetsTested rawAssetBytesRetained nativeArmGuestBootVerified translationPerformanceVerified rawProcessIdsRetained rawThreadIdsRetained",false),
    ...fields("syntheticApkBuilt syntheticApkInstalled signedAssetInventoryVerified nativeAssetRandomAccessVerified nativeAssetEofRewindVerified nativeAssetWholeBufferVerified appResultObserved probeCompleted translationAdvertisementVerified arm64InstallAttempted installedArm64AbiSelected translatedArm64NativeAssetVerified",true),
    ...env,packageIdentity:{elfMachine:183,elfClassBits:64,elfType:3,nativeLibraryEntries:1,librarySha256:"d2ec42085d9cb25c76ab5453f4421e96ccac34c9fa38200b2f777dc681739ada",apkSha256:"64714ced1aadd9096f35a4017f70359879dfbe3ceff69d0bad1e8904ffdbdd62"},
    signedAssetInventory,application:{outcome:"pass",identityVerified:true,libraryLoaded:true,phases,trace},instrumentationResultCode:-1,outcome:"arm64_app_asset_seek_eof_rewind_and_whole_buffer_via_translation_verified"},
    oracleSelfTest:{negativeControlsRejected:172,...fields("oracleSelfTestPassed arm64MachineAndCallerTidRequired x86GuestAndBridgeAdvertisementRequired arm64PackageSelectionRequired signedAssetInventoryRequired allSeekModesRequired nativeEofAndRewindRequired wholeBufferAndCloseRequired independentByteDigestsRequired partialNotPromoted",true)},
    inventorySelfTest:{...fields("inventoryOraclePassed noBundledRetry incompletePackageRejected missingPackageFailureStops initialDataLayoutOraclePassed missingOrAmbiguousDataRejected",true),rawSdkOutputRetained:false}};
  equal(r,expected,"record");
  const a=r.aggregate, ps=a.application.phases, rows=ps.flatMap(p=>p.reads),bytes=rows.reduce((s,v)=>s+v.matches,0),closes=ps.reduce((s,v)=>s+v.native.closes,0);
  assert(ps.every(p=>p.native.machine===a.packageIdentity.elfMachine&&p.native.pointerBytes*8===a.packageIdentity.elfClassBits&&p.native.uidMatches===1&&p.native.pidMatches===1&&p.native.tidMatches===1&&p.javaCallerRetained)&&rows.every(v=>v.offset+v.length<=4096&&v.matches===v.length&&v.otherBytes===0)&&bytes===9898&&rows.length===12&&closes===4&&new Set(rows.map(v=>v.sha256)).size===12,"asset accounting");
  return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,uidPidTidMatches:ps.length,signedAssetEntries:2,storedZipMethod:0,deflatedZipMethod:8,assetBytes:8192,nativeGenerations:ps.length,flags:ps.map(p=>p.native.flags),nativeCloseCalls:closes,readObservations:rows.length,exactByteObservations:bytes,otherBytes:0,distinctDigests:12,seekSet:1024,seekCur:1152,seekEnd:4023,eof:0,rewind:0,tailBytesPerAsset:73,wholeBufferBytesPerAsset:4096,observedEvents:a.application.trace.length,translatedArm64NativeAssetVerified:true,nativeArm64RuntimeVerified:false,assetPerformanceVerified:false,zeroCopyVerified:false,concurrentAssetAccessVerified:false,translationPerformanceVerified:false,gameAssetsTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppAssetsArchiveNegatives(r,prior,nativePrior){
  let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x));const at=(x,path)=>path.reduce((v,k)=>v[k],x);
  const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyArmAppAssetsArchive(copy,prior,nativePrior)}catch(e){err=e}if(!err?.message.startsWith("ARM APP ASSETS: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
  const walk=(v,path)=>{
    if(v===null||typeof v!=="object")return;
    if(Array.isArray(v)){
      trial(path,a=>a.push(null));
      for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}
    }else{
      trial(path,a=>a.unexpectedRawField=1);
      for(const k of Object.keys(v))trial(path,a=>delete a[k]);
    }
    for(const [k,x] of Object.entries(v)){
      if(x!==null&&typeof x==="object")walk(x,[...path,k]);
      else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});
    }
  };walk(r,[]);return rejected;
}

const armAppAssetsRecord=JSON.parse(readFileSync(new URL("./evidence/47620538543.json",import.meta.url),"utf8"));
const armAppAssetsArchive=verifyArmAppAssetsArchive(armAppAssetsRecord,armAppBufferRecord,nativeAssetRecord);
const armAppAssetsNegatives=checkArmAppAssetsArchiveNegatives(armAppAssetsRecord,armAppBufferRecord,nativeAssetRecord);
// Batch 54: translated ARM64 native condition handoff, checked against independent x86 archive.
function verifyArmAppSyncArchive(r,prior,nativePrior){
  const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP SYNC: "+msg)};
  const equal=(x,y,p)=>{
    if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
    assert(Array.isArray(x)===Array.isArray(y),p);
    const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();
    assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
    for(const k of yk)equal(x[k],y[k],p+"."+k);
  };
  const fields=(ks,v)=>Object.fromEntries(ks.split(" ").map(k=>[k,v]));
  const sourceRevision="1400fbd5134341f7a8902bf75416bb03e0ca8b60",run=47621382014;
  assert(prior.run===47620538543&&prior.aggregate.guestIdentity.abi==="x86_64"&&prior.aggregate.packageIdentity.elfMachine===183,"translated environment reference");
  assert(nativePrior.run===47597523016&&nativePrior.aggregate.packageIdentity.elfMachine===62,"native x86 synchronization reference");
  const envKeys=["libpulseRepair","emulatorProvisionExitCode","runtimeDiagnostic","emulatorVersion","accelerationUsable","publicSdkInventory","ndkInventory","guestIdentity","translationAdmission","installExitCode","installSuccessMarker","packageAbiQueryExitCode"];
  const env=Object.fromEntries(envKeys.map(k=>[k,prior.aggregate[k]]));
  const hash=g=>{let h=2166136261;for(let i=0;i<1024;i++)h=Math.imul(h^((g*71+i*13+Math.floor(i/17)*29)&255),16777619)>>>0;return h};
  const trace=Array.from({length:15},(_,i)=>i+1);
  const native={machine:183,pointerBytes:8,uidMatches:1,pidMatches:1,monotonicClock:1,workerDistinct:1,workerIdentity:1,emptyWake:1,timeoutVerified:1,timeoutMs:200,consumed:2,pending:0,matches1:1024,matches2:1024,hash1:hash(1),hash2:hash(2),created:1,joined:1,workerCondDestroyed:1,callerCondDestroyed:1,mutexDestroyed:1,condAttrDestroyed:1,callerUnlocked:1,eventCount:15,tidMatches:1};
  const {tidMatches,...x86}=native;
  equal({...x86,machine:62},nativePrior.aggregate.application.native,"independent x86 synchronization reference");
  const expected={run,job:145993018367,sourceRevision,aggregate:{schema:1,evidenceKind:"owned_single_x86_64_app_translated_arm64_native_sync",run:String(run),sourceRevision,
    ...fields("gameApkBuilt gameApkInstalled privateAssetsUsed externalProbeTargets sharedGameplayVerified physicalPhonePairVerified nativeArm64Verified vulkanPresentationVerified physicalDisplayVerified screenshotsRetained nativeThreadPoolVerified lockFreeOrderingVerified schedulerPerformanceVerified gameNativeThreadsTested rawThreadIdsRetained rawPayloadRetained nativeArmGuestBootVerified translationPerformanceVerified rawProcessIdsRetained",false),
    ...fields("syntheticApkBuilt syntheticApkInstalled nativeConditionHandoffVerified nativeMonotonicTimeoutVerified nativeSyncRetirementVerified appResultObserved probeCompleted translationAdvertisementVerified arm64InstallAttempted installedArm64AbiSelected translatedArm64NativeSyncVerified",true),
    ...env,packageIdentity:{elfMachine:183,elfClassBits:64,elfType:3,nativeLibraryEntries:1,librarySha256:"c042c1391c2849524182393a41c533d4dba163a0cd58a3aa2e2c82c9f746f3ef",apkSha256:"5d40cdafa0808a9ec2d2f064d000ec1b39c713d8d256d527f9f81ca7e51b0f79"},
    application:{outcome:"pass",identityVerified:true,libraryLoaded:true,javaCallerRetained:true,native,trace},instrumentationResultCode:-1,outcome:"arm64_app_native_condition_empty_wake_timeout_payload_handoff_retirement_via_translation_verified"},
    oracleSelfTest:{negativeControlsRejected:98,...fields("oracleSelfTestPassed arm64MachineAndCallerTidRequired x86GuestAndBridgeAdvertisementRequired arm64PackageSelectionRequired emptySignalNotWorkRequired monotonicTimeoutRequired twoPayloadChecksumsRequired joinBeforeDestroyRequired partialNotPromoted",true)},
    inventorySelfTest:{...fields("inventoryOraclePassed noBundledRetry incompletePackageRejected missingPackageFailureStops initialDataLayoutOraclePassed missingOrAmbiguousDataRejected",true),rawSdkOutputRetained:false}};
  equal(r,expected,"record");
  const a=r.aggregate, app=a.application,v=app.native;
  assert(v.machine===a.packageIdentity.elfMachine&&v.pointerBytes*8===a.packageIdentity.elfClassBits&&v.uidMatches===1&&v.pidMatches===1&&v.tidMatches===1&&v.workerDistinct===1&&v.workerIdentity===1&&app.javaCallerRetained&&v.emptyWake===1&&v.timeoutMs>=200&&v.timeoutVerified===1&&v.matches1+v.matches2===2048&&v.consumed===2&&v.pending===0&&v.created===1&&v.joined===1&&v.workerCondDestroyed+v.callerCondDestroyed===2&&v.mutexDestroyed===1&&v.condAttrDestroyed===1&&v.callerUnlocked===1&&app.trace.length===v.eventCount,"synchronization accounting");
  return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,uidPidTidMatches:true,workerDistinct:true,workerIdentityVerified:true,monotonicClockVerified:true,emptyWakeObserved:true,timeoutVerified:true,timeoutMs:v.timeoutMs,payloadHandoffs:v.consumed,pending:v.pending,exactByteComparisons:v.matches1+v.matches2,checksums:[v.hash1,v.hash2],workerJoins:v.joined,conditionsDestroyed:v.workerCondDestroyed+v.callerCondDestroyed,mutexDestroyed:true,callerUnlocked:true,javaCallerRetained:true,observedEvents:v.eventCount,translatedArm64NativeSyncVerified:true,nativeArm64RuntimeVerified:false,nativeThreadPoolVerified:false,lockFreeOrderingVerified:false,schedulerPerformanceVerified:false,translationPerformanceVerified:false,gameNativeThreadsTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppSyncArchiveNegatives(r,prior,nativePrior){
  let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x));const at=(x,path)=>path.reduce((v,k)=>v[k],x);
  const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyArmAppSyncArchive(copy,prior,nativePrior)}catch(e){err=e}if(!err?.message.startsWith("ARM APP SYNC: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
  const walk=(v,path)=>{
    if(v===null||typeof v!=="object")return;
    if(Array.isArray(v)){
      trial(path,a=>a.push(null));
      for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}
    }else{
      trial(path,a=>a.unexpectedRawField=1);
      for(const k of Object.keys(v))trial(path,a=>delete a[k]);
    }
    for(const [k,x] of Object.entries(v)){
      if(x!==null&&typeof x==="object")walk(x,[...path,k]);
      else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});
    }
  };walk(r,[]);return rejected;
}

const armAppSyncRecord=JSON.parse(readFileSync(new URL("./evidence/47621382014.json",import.meta.url),"utf8"));
const armAppSyncArchive=verifyArmAppSyncArchive(armAppSyncRecord,armAppAssetsRecord,nativeSyncRecord);
const armAppSyncNegatives=checkArmAppSyncArchiveNegatives(armAppSyncRecord,armAppAssetsRecord,nativeSyncRecord);
// Batch 55: translated ARM64 native ALooper epochs, checked against independent x86 archive.
function verifyArmAppLooperArchive(r,prior,nativePrior){
  const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP LOOPER: "+msg)};
  const equal=(x,y,p)=>{
    if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
    assert(Array.isArray(x)===Array.isArray(y),p);
    const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();
    assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
    for(const k of yk)equal(x[k],y[k],p+"."+k);
  };
  const fields=(ks,v)=>Object.fromEntries(ks.split(" ").map(k=>[k,v]));
  const sourceRevision="2476c89a64d15a6f3e24336ab7a3719fb68f0867",run=47622189700;
  assert(prior.run===47621382014&&prior.aggregate.guestIdentity.abi==="x86_64"&&prior.aggregate.packageIdentity.elfMachine===183,"translated environment reference");
  assert(nativePrior.run===47609908074&&nativePrior.aggregate.packageIdentity.elfMachine===62,"native x86 looper reference");
  const envKeys=["libpulseRepair","emulatorProvisionExitCode","runtimeDiagnostic","emulatorVersion","accelerationUsable","publicSdkInventory","ndkInventory","guestIdentity","translationAdmission","installExitCode","installSuccessMarker","packageAbiQueryExitCode"];
  const env=JSON.parse(JSON.stringify(Object.fromEntries(envKeys.map(k=>[k,prior.aggregate[k]]))));
  env.publicSdkInventory.availableGiBAtStart=87;
  const trace=Array.from({length:20},(_,i)=>i+1);
  const native={machine:183,pointerBytes:8,uidMatches:1,pidMatches:1,workerDistinct:1,workerIdentity:1,freshLooper:1,looperPrepared:1,fdFlags:1,adds:2,writes:4,readiness:2,firstId:101,firstValue:3+5,drainedFirst:1,removedWhileReadable:1,idleAfterRemove:1,pendingValue:11,drainedDetached:1,secondId:202,secondValue:13,drainedSecond:1,removes:2,finalIdle:1,fdClosed:1,workerCreated:1,workerJoined:1,tidMatches:1,eventCount:20};
  const {tidMatches,...x86}=native;
  equal({...x86,machine:62},nativePrior.aggregate.application.native,"independent x86 looper reference");
  const expected={run,job:145995533634,sourceRevision,aggregate:{schema:1,evidenceKind:"owned_single_x86_64_app_translated_arm64_native_looper",run:String(run),sourceRevision,
    ...fields("gameApkBuilt gameApkInstalled privateAssetsUsed externalProbeTargets sharedGameplayVerified physicalPhonePairVerified nativeArm64Verified vulkanPresentationVerified physicalDisplayVerified screenshotsRetained crossThreadLooperWakeVerified concurrentCallbackRetirementVerified schedulerPerformanceVerified gameEventLoopTested rawThreadIdsRetained rawDescriptorsRetained nativeArmGuestBootVerified translationPerformanceVerified rawProcessIdsRetained",false),
    ...fields("syntheticApkBuilt syntheticApkInstalled nativeLooperReadinessVerified nativeLooperDeregistrationVerified nativeLooperRearmAndRetirementVerified appResultObserved probeCompleted translationAdvertisementVerified arm64InstallAttempted installedArm64AbiSelected translatedArm64NativeLooperVerified",true),
    ...env,packageIdentity:{elfMachine:183,elfClassBits:64,elfType:3,nativeLibraryEntries:1,librarySha256:"6e29610cef21c534d7bf2c896e2d9c07bc1827148cf27e337b51fabd5c3e7a39",apkSha256:"16e898f5afc2d3258a2a436dfb38404c9ecfa7360a8a24e31404c84fa5ef3cab"},
    application:{outcome:"pass",identityVerified:true,libraryLoaded:true,javaCallerRetained:true,native,trace},instrumentationResultCode:-1,outcome:"arm64_app_native_looper_readiness_detach_preserved_counter_rearm_retirement_via_translation_verified"},
    oracleSelfTest:{negativeControlsRejected:117,...fields("oracleSelfTestPassed arm64MachineAndCallerTidRequired x86GuestAndBridgeAdvertisementRequired arm64PackageSelectionRequired nonCallbackReadinessRequired detachedReadableFdIdleRequired pendingCounterPreservedRequired freshRegistrationIdentityRequired removeCloseJoinRequired partialNotPromoted",true)},
    inventorySelfTest:{...fields("inventoryOraclePassed noBundledRetry incompletePackageRejected missingPackageFailureStops initialDataLayoutOraclePassed missingOrAmbiguousDataRejected",true),rawSdkOutputRetained:false}};
  equal(r,expected,"record");
  const a=r.aggregate,app=a.application,v=app.native;
  assert(v.machine===a.packageIdentity.elfMachine&&v.pointerBytes*8===a.packageIdentity.elfClassBits&&v.uidMatches===1&&v.pidMatches===1&&v.tidMatches===1&&v.workerDistinct===1&&v.workerIdentity===1&&app.javaCallerRetained&&v.adds===v.removes&&v.readiness===v.adds&&v.firstId!==v.secondId&&v.writes===4&&v.firstValue===8&&v.pendingValue===11&&v.secondValue===13&&v.drainedFirst+v.drainedDetached+v.drainedSecond===3&&v.removedWhileReadable===1&&v.idleAfterRemove+v.finalIdle===2&&v.fdClosed===1&&v.workerCreated===1&&v.workerJoined===1&&app.trace.length===v.eventCount,"looper accounting");
  return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,uidPidTidMatches:true,workerDistinct:true,workerIdentityVerified:true,adds:v.adds,removes:v.removes,writes:v.writes,readinessNotifications:v.readiness,registrationIds:[v.firstId,v.secondId],counterValues:[v.firstValue,v.pendingValue,v.secondValue],drainedReads:3,removedWhileReadable:true,detachedCounterPreserved:true,idleTimeouts:2,fdClosed:true,workerJoined:true,javaCallerRetained:true,observedEvents:v.eventCount,translatedArm64NativeLooperVerified:true,nativeArm64RuntimeVerified:false,crossThreadLooperWakeVerified:false,concurrentCallbackRetirementVerified:false,schedulerPerformanceVerified:false,translationPerformanceVerified:false,gameEventLoopTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppLooperArchiveNegatives(r,prior,nativePrior){
  let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x));const at=(x,path)=>path.reduce((v,k)=>v[k],x);
  const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyArmAppLooperArchive(copy,prior,nativePrior)}catch(e){err=e}if(!err?.message.startsWith("ARM APP LOOPER: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
  const walk=(v,path)=>{
    if(v===null||typeof v!=="object")return;
    if(Array.isArray(v)){
      trial(path,a=>a.push(null));
      for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}
    }else{
      trial(path,a=>a.unexpectedRawField=1);
      for(const k of Object.keys(v))trial(path,a=>delete a[k]);
    }
    for(const [k,x] of Object.entries(v)){
      if(x!==null&&typeof x==="object")walk(x,[...path,k]);
      else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});
    }
  };walk(r,[]);return rejected;
}

const armAppLooperRecord=JSON.parse(readFileSync(new URL("./evidence/47622189700.json",import.meta.url),"utf8"));
const armAppLooperArchive=verifyArmAppLooperArchive(armAppLooperRecord,armAppSyncRecord,nativeLooperRecord);
const armAppLooperNegatives=checkArmAppLooperArchiveNegatives(armAppLooperRecord,armAppSyncRecord,nativeLooperRecord);
// Batch 56: translated ARM64 native timerfd lifecycle, checked against independent x86 archive.
function verifyArmAppTimerfdArchive(r,prior,nativePrior){
  const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP TIMERFD: "+msg)};
  const equal=(x,y,p)=>{
    if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
    assert(Array.isArray(x)===Array.isArray(y),p);
    const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();
    assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
    for(const k of yk)equal(x[k],y[k],p+"."+k);
  };
  const fields=(ks,v)=>Object.fromEntries(ks.split(" ").map(k=>[k,v]));
  const sourceRevision="f29123a2206ef382804452f3d5b3e9affb0d7d72",run=47622976524;
  assert(prior.run===47622189700&&prior.aggregate.guestIdentity.abi==="x86_64"&&prior.aggregate.packageIdentity.elfMachine===183,"translated environment reference");
  assert(nativePrior.run===47612392855&&nativePrior.aggregate.packageIdentity.elfMachine===62,"native x86 timerfd reference");
  const envKeys=["libpulseRepair","emulatorProvisionExitCode","runtimeDiagnostic","emulatorVersion","accelerationUsable","publicSdkInventory","ndkInventory","guestIdentity","translationAdmission","installExitCode","installSuccessMarker","packageAbiQueryExitCode"];
  const env=JSON.parse(JSON.stringify(Object.fromEntries(envKeys.map(k=>[k,prior.aggregate[k]]))));
  const trace=Array.from({length:19},(_,i)=>i+1);
  const native={machine:183,pointerBytes:8,uidMatches:1,pidMatches:1,timerCreated:1,fdFlags:1,initialIdle:1,initialDisarmed:1,arms:4,disarms:2,pendingBeforeCancel:1,remainingOnCancel:1,afterPendingCancelIdle:1,afterPendingCancelDisarmed:1,firstReady:1,firstCount:1,firstDrained:1,firstDisarmed:1,unreadReady:1,unreadDisarmed:1,afterUnreadCancelIdle:1,afterUnreadCancelDisarmed:1,absoluteArm:1,finalReady:1,finalCount:1,finalDrained:1,finalDisarmed:1,fdClosed:1,callerRetained:1,tidMatches:1,eventCount:19};
  const {tidMatches,...x86}=native;
  equal({...x86,machine:62},nativePrior.aggregate.application.native,"independent x86 timerfd reference");
  const expected={run,job:145998019362,sourceRevision,aggregate:{schema:1,evidenceKind:"owned_single_x86_64_app_translated_arm64_native_timerfd",run:String(run),sourceRevision,
    ...fields("gameApkBuilt gameApkInstalled privateAssetsUsed externalProbeTargets sharedGameplayVerified physicalPhonePairVerified nativeArm64Verified vulkanPresentationVerified physicalDisplayVerified screenshotsRetained concurrentTimerAccessVerified periodicTimerCoalescingVerified schedulerPerformanceVerified gameTimerLoopTested rawThreadIdsRetained rawDescriptorsRetained nativeArmGuestBootVerified translationPerformanceVerified rawProcessIdsRetained",false),
    ...fields("syntheticApkBuilt syntheticApkInstalled nativeTimerfdPendingCancellationVerified nativeTimerfdUnreadCancellationVerified nativeTimerfdFreshOneShotVerified appResultObserved probeCompleted translationAdvertisementVerified arm64InstallAttempted installedArm64AbiSelected translatedArm64NativeTimerfdVerified",true),
    ...env,packageIdentity:{elfMachine:183,elfClassBits:64,elfType:3,nativeLibraryEntries:1,librarySha256:"1275faaeb86e489f7626aab2e292caac9b06a341c2d9077f1719e97f3f2959a3",apkSha256:"5b960d6825bee574acc0398404af31d472ea5f0dd0a10c4aabcd63d9251a8f9b"},
    application:{outcome:"pass",identityVerified:true,libraryLoaded:true,javaCallerRetained:true,native,trace},instrumentationResultCode:-1,outcome:"arm64_app_native_timerfd_pending_and_unread_cancel_fresh_one_shot_via_translation_verified"},
    oracleSelfTest:{negativeControlsRejected:119,...fields("oracleSelfTestPassed arm64MachineAndCallerTidRequired x86GuestAndBridgeAdvertisementRequired arm64PackageSelectionRequired pendingCancellationRequired unreadReadinessCancellationRequired exactOneShotCountsRequired absoluteRearmRequired disarmAndCloseRequired partialNotPromoted",true)},
    inventorySelfTest:{...fields("inventoryOraclePassed noBundledRetry incompletePackageRejected missingPackageFailureStops initialDataLayoutOraclePassed missingOrAmbiguousDataRejected",true),rawSdkOutputRetained:false}};
  equal(r,expected,"record");
  const a=r.aggregate,app=a.application,v=app.native;
  const ready=v.firstReady+v.unreadReady+v.finalReady,idle=v.initialIdle+v.pendingBeforeCancel+v.afterPendingCancelIdle+v.firstDrained+v.afterUnreadCancelIdle+v.finalDrained;
  assert(v.machine===a.packageIdentity.elfMachine&&v.pointerBytes*8===a.packageIdentity.elfClassBits&&v.uidMatches===1&&v.pidMatches===1&&v.tidMatches===1&&v.callerRetained===1&&app.javaCallerRetained&&v.arms===4&&v.disarms===2&&v.pendingBeforeCancel===1&&v.remainingOnCancel===1&&ready===3&&idle===6&&v.firstCount===1&&v.finalCount===1&&v.unreadDisarmed===1&&v.afterUnreadCancelDisarmed===1&&v.absoluteArm===1&&v.finalDisarmed===1&&v.fdClosed===1&&app.trace.length===v.eventCount,"timerfd accounting");
  return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,uidPidTidMatches:true,arms:v.arms,explicitDisarms:v.disarms,readinessObservations:ready,exactCounts:[v.firstCount,v.finalCount],pendingCancellationVerified:true,unreadExpirationCleared:true,absoluteFreshOneShotVerified:true,idleChecks:idle,fdClosed:true,javaCallerRetained:true,observedEvents:v.eventCount,translatedArm64NativeTimerfdVerified:true,nativeArm64RuntimeVerified:false,concurrentTimerAccessVerified:false,periodicTimerCoalescingVerified:false,schedulerPerformanceVerified:false,translationPerformanceVerified:false,gameTimerLoopTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppTimerfdArchiveNegatives(r,prior,nativePrior){
  let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x));const at=(x,path)=>path.reduce((v,k)=>v[k],x);
  const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyArmAppTimerfdArchive(copy,prior,nativePrior)}catch(e){err=e}if(!err?.message.startsWith("ARM APP TIMERFD: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
  const walk=(v,path)=>{
    if(v===null||typeof v!=="object")return;
    if(Array.isArray(v)){
      trial(path,a=>a.push(null));
      for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}
    }else{
      trial(path,a=>a.unexpectedRawField=1);
      for(const k of Object.keys(v))trial(path,a=>delete a[k]);
    }
    for(const [k,x] of Object.entries(v)){
      if(x!==null&&typeof x==="object")walk(x,[...path,k]);
      else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});
    }
  };walk(r,[]);return rejected;
}

const armAppTimerfdRecord=JSON.parse(readFileSync(new URL("./evidence/47622976524.json",import.meta.url),"utf8"));
const armAppTimerfdArchive=verifyArmAppTimerfdArchive(armAppTimerfdRecord,armAppLooperRecord,nativeTimerFdRecord);
const armAppTimerfdNegatives=checkArmAppTimerfdArchiveNegatives(armAppTimerfdRecord,armAppLooperRecord,nativeTimerFdRecord);
// Batch 57: translated ARM64 native file mapping, checked against independent x86 archive.
function verifyArmAppFileMappingArchive(r,prior,nativePrior){
  const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP FILE MAPPING: "+msg)};
  const equal=(x,y,p)=>{
    if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
    assert(Array.isArray(x)===Array.isArray(y),p);
    const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();
    assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
    for(const k of yk)equal(x[k],y[k],p+"."+k);
  };
  const fields=(ks,v)=>Object.fromEntries(ks.split(" ").map(k=>[k,v]));
  const sourceRevision="eaa82e5e33272f8ba7adaca36a7c68afac32014d",run=47623771258;
  assert(prior.run===47622976524&&prior.aggregate.guestIdentity.abi==="x86_64"&&prior.aggregate.packageIdentity.elfMachine===183,"translated environment reference");
  assert(nativePrior.run===47611596961&&nativePrior.aggregate.packageIdentity.elfMachine===62,"native x86 mapping reference");
  const envKeys=["libpulseRepair","emulatorProvisionExitCode","runtimeDiagnostic","emulatorVersion","accelerationUsable","publicSdkInventory","ndkInventory","guestIdentity","translationAdmission","installExitCode","installSuccessMarker","packageAbiQueryExitCode"];
  const env=JSON.parse(JSON.stringify(Object.fromEntries(envKeys.map(k=>[k,prior.aggregate[k]]))));
  env.publicSdkInventory.availableGiBAtStart=83;
  const trace=Array.from({length:19},(_,i)=>i+1);
  const p=4096;
  const hash=g=>{let h=2166136261;for(let i=0;i<p;i++)h=Math.imul(h^((g*67+i*13+Math.floor(i/17)*29)&255),16777619)>>>0;return h};
  const native={machine:183,pointerBytes:8,uidMatches:1,pidMatches:1,pageBytes:p,fileBytes:3*p,dirOwned:1,fileOwned:1,initialSizeVerified:1,initialWriteBytes:3*p,maps:2,privateInitialMatches:p,privateInitialHash:hash(21),sharedInitialMatches:p,sharedInitialHash:hash(21),privateWriteBytes:p,privateModifiedMatches:p,privateModifiedHash:hash(22),sharedAfterPrivateMatches:p,sharedAfterPrivateHash:hash(21),fileAfterPrivateMatches:p,fileAfterPrivateHash:hash(21),privateUnmapped:1,ownerClosed:1,sharedAfterCloseMatches:p,sharedAfterCloseHash:hash(21),sharedWriteBytes:p,sharedModifiedMatches:p,sharedModifiedHash:hash(23),syncSucceeded:1,reopenedSameFile:1,firstPageMatches:p,firstPageHash:hash(11),middlePageMatches:p,middlePageHash:hash(23),lastPageMatches:p,lastPageHash:hash(31),eofVerified:1,readerClosed:1,sharedUnmapped:1,unlinked:1,absentVerified:1,dirClosed:1,callerRetained:1,tidMatches:1,eventCount:19};
  const {tidMatches,...x86}=native;
  equal({...x86,machine:62},nativePrior.aggregate.application.native,"independent x86 file mapping reference");
  const expected={run,job:146000488725,sourceRevision,aggregate:{schema:1,evidenceKind:"owned_single_x86_64_app_translated_arm64_native_file_mapping",run:String(run),sourceRevision,
    ...fields("gameApkBuilt gameApkInstalled privateAssetsUsed externalProbeTargets sharedGameplayVerified physicalPhonePairVerified nativeArm64Verified vulkanPresentationVerified physicalDisplayVerified screenshotsRetained concurrentMappingAccessVerified physicalStorageDurabilityVerified mappingPerformanceVerified gameFileMappingTested rawThreadIdsRetained rawPathsDescriptorsOrAddressesRetained nativeArmGuestBootVerified translationPerformanceVerified rawProcessIdsRetained",false),
    ...fields("syntheticApkBuilt syntheticApkInstalled nativePrivateFileMappingIsolationVerified nativeSharedMappingAfterFdCloseVerified nativeFileMappingReopenAndCleanupVerified appResultObserved probeCompleted translationAdvertisementVerified arm64InstallAttempted installedArm64AbiSelected translatedArm64NativeFileMappingVerified",true),
    ...env,packageIdentity:{elfMachine:183,elfClassBits:64,elfType:3,nativeLibraryEntries:1,librarySha256:"07a601d384067c0d377baf9766f2d68f644346affeae02e98c4a264edbf58718",apkSha256:"98c5cb1acd86ec7dc8bca991a9123a3ad0a99e2d7862f70d1cf75f82c7dcf768"},
    application:{outcome:"pass",identityVerified:true,libraryLoaded:true,javaCallerRetained:true,native,trace},instrumentationResultCode:-1,outcome:"arm64_app_native_file_mapping_private_isolation_shared_visibility_after_fd_close_via_translation_verified"},
    oracleSelfTest:{negativeControlsRejected:149,...fields("oracleSelfTestPassed arm64MachineAndCallerTidRequired x86GuestAndBridgeAdvertisementRequired arm64PackageSelectionRequired pageSizeAndOffsetRequired privateMappingIsolationRequired sharedMappingAfterFdCloseRequired reopenedFileAndAdjacentPagesRequired syncUnmapAndCleanupRequired partialNotPromoted",true)},
    inventorySelfTest:{...fields("inventoryOraclePassed noBundledRetry incompletePackageRejected missingPackageFailureStops initialDataLayoutOraclePassed missingOrAmbiguousDataRejected",true),rawSdkOutputRetained:false}};
  equal(r,expected,"record");
  const a=r.aggregate,app=a.application,v=app.native;
  const compared=Object.entries(v).filter(([k])=>k.endsWith("Matches")&&!["uidMatches","pidMatches","tidMatches"].includes(k)).reduce((s,[k,x])=>s+x,0);
  const written=v.initialWriteBytes+v.privateWriteBytes+v.sharedWriteBytes;
  assert(v.machine===a.packageIdentity.elfMachine&&v.pointerBytes*8===a.packageIdentity.elfClassBits&&v.uidMatches===1&&v.pidMatches===1&&v.tidMatches===1&&v.callerRetained===1&&app.javaCallerRetained&&v.maps===v.privateUnmapped+v.sharedUnmapped&&compared===10*p&&written===5*p&&v.fileBytes===3*p&&v.privateModifiedHash!==v.sharedAfterPrivateHash&&v.sharedAfterPrivateHash===v.fileAfterPrivateHash&&v.sharedAfterCloseHash===v.sharedInitialHash&&v.sharedModifiedHash===v.middlePageHash&&v.syncSucceeded===1&&v.reopenedSameFile===1&&v.ownerClosed===1&&v.readerClosed===1&&v.dirClosed===1&&v.eofVerified===1&&v.unlinked===1&&v.absentVerified===1&&app.trace.length===v.eventCount,"mapping accounting");
  return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,uidPidTidMatches:true,pageBytes:p,fileBytes:v.fileBytes,maps:v.maps,unmaps:v.privateUnmapped+v.sharedUnmapped,exactByteComparisons:compared,byteWrites:written,checksums:[11,21,22,23,31].map(hash),privateIsolationVerified:true,sharedAfterFdCloseVerified:true,syncVerified:true,sameFileReopenVerified:true,adjacentPagesVerified:true,eofVerified:true,fileRemoved:true,javaCallerRetained:true,observedEvents:v.eventCount,translatedArm64NativeFileMappingVerified:true,nativeArm64RuntimeVerified:false,actual16KiBGuestVerified:false,concurrentMappingAccessVerified:false,physicalStorageDurabilityVerified:false,mappingPerformanceVerified:false,translationPerformanceVerified:false,gameFileMappingTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppFileMappingArchiveNegatives(r,prior,nativePrior){
  let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x));const at=(x,path)=>path.reduce((v,k)=>v[k],x);
  const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyArmAppFileMappingArchive(copy,prior,nativePrior)}catch(e){err=e}if(!err?.message.startsWith("ARM APP FILE MAPPING: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
  const walk=(v,path)=>{
    if(v===null||typeof v!=="object")return;
    if(Array.isArray(v)){
      trial(path,a=>a.push(null));
      for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}
    }else{
      trial(path,a=>a.unexpectedRawField=1);
      for(const k of Object.keys(v))trial(path,a=>delete a[k]);
    }
    for(const [k,x] of Object.entries(v)){
      if(x!==null&&typeof x==="object")walk(x,[...path,k]);
      else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});
    }
  };walk(r,[]);return rejected;
}

const armAppFileMappingRecord=JSON.parse(readFileSync(new URL("./evidence/47623771258.json",import.meta.url),"utf8"));
const armAppFileMappingArchive=verifyArmAppFileMappingArchive(armAppFileMappingRecord,armAppTimerfdRecord,nativeFileMappingRecord);
const armAppFileMappingNegatives=checkArmAppFileMappingArchiveNegatives(armAppFileMappingRecord,armAppTimerfdRecord,nativeFileMappingRecord);
// Batch 58: translated ARM64 native seqpacket, checked against independent x86 archive.
function verifyArmAppSeqpacketArchive(r,prior,nativePrior){
  const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP SEQPACKET: "+msg)};
  const equal=(x,y,p)=>{
    if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
    assert(Array.isArray(x)===Array.isArray(y),p);
    const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();
    assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
    for(const k of yk)equal(x[k],y[k],p+"."+k);
  };
  const fields=(ks,v)=>Object.fromEntries(ks.split(" ").map(k=>[k,v]));
  const sourceRevision="f8a2233fc550f2427a653629e644f77f194dd522",run=47624602532;
  assert(prior.run===47623771258&&prior.aggregate.guestIdentity.abi==="x86_64"&&prior.aggregate.packageIdentity.elfMachine===183,"translated environment reference");
  assert(nativePrior.run===47613230851&&nativePrior.aggregate.packageIdentity.elfMachine===62,"native x86 seqpacket reference");
  const envKeys=["libpulseRepair","emulatorProvisionExitCode","runtimeDiagnostic","emulatorVersion","accelerationUsable","publicSdkInventory","ndkInventory","guestIdentity","translationAdmission","installExitCode","installSuccessMarker","packageAbiQueryExitCode"];
  const env=JSON.parse(JSON.stringify(Object.fromEntries(envKeys.map(k=>[k,prior.aggregate[k]]))));
  env.publicSdkInventory.availableGiBAtStart=87;
  const trace=Array.from({length:19},(_,i)=>i+1);
  const hash=(g,n)=>{let h=2166136261;for(let i=0;i<n;i++)h=Math.imul(h^((g*71+i*29+(i>>2)*17)&255),16777619)>>>0;return h};
  const native={machine:183,pointerBytes:8,uidMatches:1,pidMatches:1,pairCreated:1,socketTypes:2,fdFlags:2,peerIdentities:2,initialIdleA:1,initialIdleB:1,sendFirst:37,sendOversized:113,sendThird:41,peekBytes:37,peekHash:hash(1,37),firstBytes:37,firstHash:hash(1,37),truncatedReportedBytes:113,truncatedCopiedBytes:29,truncatedHash:hash(2,29),truncationFlag:1,tailUntouched:1,thirdBytes:41,thirdHash:hash(3,41),drainedB:1,shutdownA:1,eofB:1,reverseSent:23,reverseBytes:23,reverseHash:hash(4,23),drainedA:1,shutdownB:1,eofA:1,closedA:1,closedB:1,callerRetained:1,tidMatches:1,eventCount:19};
  const {tidMatches,...x86}=native;
  equal({...x86,machine:62},nativePrior.aggregate.application.native,"independent x86 seqpacket reference");
  const expected={run,job:146003108430,sourceRevision,aggregate:{schema:1,evidenceKind:"owned_single_x86_64_app_translated_arm64_native_seqpacket",run:String(run),sourceRevision,
    ...fields("gameApkBuilt gameApkInstalled privateAssetsUsed externalProbeTargets sharedGameplayVerified physicalPhonePairVerified nativeArm64Verified vulkanPresentationVerified physicalDisplayVerified screenshotsRetained concurrentSocketAccessVerified crossProcessSocketVerified socketPerformanceVerified gameTransportTested rawThreadIdsRetained rawDescriptorsRetained nativeArmGuestBootVerified translationPerformanceVerified rawProcessIdsRetained",false),
    ...fields("syntheticApkBuilt syntheticApkInstalled nativeSeqpacketBoundariesVerified nativeSeqpacketTruncationVerified nativeSeqpacketHalfCloseVerified appResultObserved probeCompleted translationAdvertisementVerified arm64InstallAttempted installedArm64AbiSelected translatedArm64NativeSeqpacketVerified",true),
    ...env,packageIdentity:{elfMachine:183,elfClassBits:64,elfType:3,nativeLibraryEntries:1,librarySha256:"14e08026adc94d58767cfcc34c12f79d6f7397369174dde76b8f49c1b9a8b819",apkSha256:"cfd9864e9e02936b400bcdccca8a40cb430dcc2cba0673f4598ddc365eef364b"},
    application:{outcome:"pass",identityVerified:true,libraryLoaded:true,javaCallerRetained:true,native,trace},instrumentationResultCode:-1,outcome:"arm64_app_native_seqpacket_record_boundary_truncation_and_half_close_via_translation_verified"},
    oracleSelfTest:{negativeControlsRejected:133,...fields("oracleSelfTestPassed arm64MachineAndCallerTidRequired x86GuestAndBridgeAdvertisementRequired arm64PackageSelectionRequired ownedPairIdentityRequired peekAndRecordBoundariesRequired truncationAndFollowingRecordRequired halfCloseReverseDirectionRequired exactBytesAndCloseRequired partialNotPromoted",true)},
    inventorySelfTest:{...fields("inventoryOraclePassed noBundledRetry incompletePackageRejected missingPackageFailureStops initialDataLayoutOraclePassed missingOrAmbiguousDataRejected",true),rawSdkOutputRetained:false}};
  equal(r,expected,"record");
  const a=r.aggregate,app=a.application,v=app.native;
  const sent=v.sendFirst+v.sendOversized+v.sendThird+v.reverseSent,consumed=v.firstBytes+v.truncatedCopiedBytes+v.thirdBytes+v.reverseBytes,compared=consumed+v.peekBytes,discarded=v.truncatedReportedBytes-v.truncatedCopiedBytes;
  assert(v.machine===a.packageIdentity.elfMachine&&v.pointerBytes*8===a.packageIdentity.elfClassBits&&v.uidMatches===1&&v.pidMatches===1&&v.tidMatches===1&&v.callerRetained===1&&app.javaCallerRetained&&sent===214&&consumed===130&&compared===167&&discarded===84&&sent===consumed+discarded&&v.peekHash===v.firstHash&&v.truncatedReportedBytes===v.sendOversized&&v.truncationFlag===1&&v.tailUntouched===1&&v.sendThird===v.thirdBytes&&v.reverseSent===v.reverseBytes&&v.shutdownA+v.shutdownB===2&&v.eofA+v.eofB===2&&v.closedA+v.closedB===2&&app.trace.length===v.eventCount,"seqpacket accounting");
  return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,uidPidTidMatches:true,sends:4,sentBytes:sent,consumingReads:4,consumedBytes:consumed,peekBytes:v.peekBytes,exactByteComparisons:compared,inferredDiscardedBytes:discarded,checksums:[hash(1,37),hash(2,29),hash(3,41),hash(4,23)],recordBoundariesVerified:true,truncationVerified:true,followingRecordVerified:true,reverseAfterHalfCloseVerified:true,halfCloses:2,eofObservations:2,closedDescriptors:2,javaCallerRetained:true,observedEvents:v.eventCount,translatedArm64NativeSeqpacketVerified:true,nativeArm64RuntimeVerified:false,crossProcessSocketVerified:false,concurrentSocketAccessVerified:false,socketPerformanceVerified:false,translationPerformanceVerified:false,gameTransportTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppSeqpacketArchiveNegatives(r,prior,nativePrior){
  let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x));const at=(x,path)=>path.reduce((v,k)=>v[k],x);
  const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyArmAppSeqpacketArchive(copy,prior,nativePrior)}catch(e){err=e}if(!err?.message.startsWith("ARM APP SEQPACKET: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
  const walk=(v,path)=>{
    if(v===null||typeof v!=="object")return;
    if(Array.isArray(v)){
      trial(path,a=>a.push(null));
      for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}
    }else{
      trial(path,a=>a.unexpectedRawField=1);
      for(const k of Object.keys(v))trial(path,a=>delete a[k]);
    }
    for(const [k,x] of Object.entries(v)){
      if(x!==null&&typeof x==="object")walk(x,[...path,k]);
      else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});
    }
  };walk(r,[]);return rejected;
}

const armAppSeqpacketRecord=JSON.parse(readFileSync(new URL("./evidence/47624602532.json",import.meta.url),"utf8"));
const armAppSeqpacketArchive=verifyArmAppSeqpacketArchive(armAppSeqpacketRecord,armAppFileMappingRecord,nativeSeqpacketRecord);
const armAppSeqpacketNegatives=checkArmAppSeqpacketArchiveNegatives(armAppSeqpacketRecord,armAppFileMappingRecord,nativeSeqpacketRecord);
// Batch 59: translated ARM64 owned dynamic loader, checked against independent x86 archive.
function verifyArmAppLoaderArchive(r,prior,nativePrior){
  const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP LOADER: "+msg)};
  const equal=(x,y,p)=>{
    if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
    assert(Array.isArray(x)===Array.isArray(y),p);
    const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();
    assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
    for(const k of yk)equal(x[k],y[k],p+"."+k);
  };
  const fields=(ks,v)=>Object.fromEntries(ks.split(" ").map(k=>[k,v]));
  const sourceRevision="5158f946408d6290bf07015bf064117dda973776",run=47625439368;
  assert(prior.run===47624602532&&prior.aggregate.guestIdentity.abi==="x86_64"&&prior.aggregate.packageIdentity.elfMachine===183,"translated environment reference");
  assert(nativePrior.run===47610804845&&nativePrior.aggregate.packageIdentity.elfMachine===62,"native x86 loader reference");
  const envKeys=["libpulseRepair","emulatorProvisionExitCode","runtimeDiagnostic","emulatorVersion","accelerationUsable","publicSdkInventory","ndkInventory","guestIdentity","translationAdmission","installExitCode","installSuccessMarker","packageAbiQueryExitCode"];
  const env=JSON.parse(JSON.stringify(Object.fromEntries(envKeys.map(k=>[k,prior.aggregate[k]]))));
  env.publicSdkInventory.availableGiBAtStart=83;
  const trace=Array.from({length:17},(_,i)=>i+1);
  const native={machine:183,pointerBytes:8,uidMatches:1,pidMatches:1,ownedPathFormed:1,openA:1,missingSymbolRejected:1,errorConsumed:1,lookupA:1,modulePathA:1,versionA:4101,initialValue:0,setA:111,openB:1,lookupB:1,modulePathB:1,versionB:4101,sharedValueB:111,setB:222,observedByA:222,closeA:1,lookupAfterClose:1,modulePathAfterClose:1,versionAfterClose:4101,survivingValue:222,setSurvivor:333,readSurvivor:333,closeB:1,callerTidRetained:1,tidMatches:1,eventCount:17};
  const {tidMatches,...x86}=native;
  equal({...x86,machine:62},nativePrior.aggregate.application.native,"independent x86 loader reference");
  const expected={run,job:146005755123,sourceRevision,aggregate:{schema:1,evidenceKind:"owned_single_x86_64_app_translated_arm64_native_loader",run:String(run),sourceRevision,
    ...fields("gameApkBuilt gameApkInstalled privateAssetsUsed externalProbeTargets sharedGameplayVerified physicalPhonePairVerified nativeArm64Verified vulkanPresentationVerified physicalDisplayVerified screenshotsRetained concurrentLoaderAccessVerified moduleUnmappedAfterLastCloseVerified loaderPerformanceVerified gameNativeModuleTested rawThreadIdsRetained rawHandlesPathsOrAddressesRetained nativeArmGuestBootVerified translationPerformanceVerified rawProcessIdsRetained",false),
    ...fields("syntheticApkBuilt syntheticApkInstalled nativeModuleSymbolVerified nativeModuleSharedReferenceVerified nativeModuleRetainedReferenceVerified appResultObserved probeCompleted translationAdvertisementVerified arm64InstallAttempted installedArm64AbiSelected translatedArm64NativeLoaderVerified",true),
    ...env,packageIdentity:{elfMachine:183,elfClassBits:64,elfType:3,nativeLibraryEntries:2,moduleElfMachine:183,moduleElfClassBits:64,moduleElfType:3,librarySha256:"0da1c77053a3c998757d9944c2e822175158df793728465bf99067ad0cd8a9fa",moduleSha256:"68fd35e7677ff1e10b0581546653e00d338f1b8ee790320304313f0011b05fae",apkSha256:"968b2363875fb7ffa6b60f8e191484c31ccd53c96db3fd2dd47ab636fe6c57bd",noDirectModuleDependency:true,moduleExportVerified:true},
    application:{outcome:"pass",identityVerified:true,libraryLoaded:true,javaCallerRetained:true,native,trace},instrumentationResultCode:-1,outcome:"arm64_app_native_loader_symbol_shared_reference_surviving_reference_via_translation_verified"},
    oracleSelfTest:{negativeControlsRejected:115,...fields("oracleSelfTestPassed arm64MachineAndCallerTidRequired x86GuestAndBridgeAdvertisementRequired arm64PackageSelectionRequired missingSymbolErrorRequired ownedModulePathRequired sharedModuleStateRequired freshLookupAfterFirstCloseRequired twoSuccessfulClosesRequired partialNotPromoted",true)},
    inventorySelfTest:{...fields("inventoryOraclePassed noBundledRetry incompletePackageRejected missingPackageFailureStops initialDataLayoutOraclePassed missingOrAmbiguousDataRejected",true),rawSdkOutputRetained:false}};
  equal(r,expected,"record");
  const a=r.aggregate,app=a.application,v=app.native,p=a.packageIdentity;
  const opens=v.openA+v.openB,closes=v.closeA+v.closeB,lookups=v.lookupA+v.lookupB+v.lookupAfterClose;
  assert(v.machine===p.elfMachine&&p.moduleElfMachine===v.machine&&v.pointerBytes*8===p.elfClassBits&&p.moduleElfClassBits===p.elfClassBits&&p.moduleElfType===p.elfType&&p.nativeLibraryEntries===2&&p.librarySha256!==p.moduleSha256&&p.noDirectModuleDependency&&p.moduleExportVerified&&v.uidMatches===1&&v.pidMatches===1&&v.tidMatches===1&&v.callerTidRetained===1&&app.javaCallerRetained&&opens===2&&closes===2&&lookups===3&&v.modulePathA+v.modulePathB+v.modulePathAfterClose===lookups&&v.missingSymbolRejected===1&&v.errorConsumed===1&&v.versionA===v.versionB&&v.versionB===v.versionAfterClose&&v.initialValue===0&&v.setA===v.sharedValueB&&v.setB===v.observedByA&&v.observedByA===v.survivingValue&&v.setSurvivor===v.readSurvivor&&app.trace.length===v.eventCount,"loader accounting");
  return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,moduleElfMachine:183,nativeLibraryEntries:2,installedArm64AbiSelected:true,uidPidTidMatches:true,noDirectModuleDependency:true,moduleExportVerified:true,opens,closes,successfulLookups:lookups,rejectedMissingSymbols:v.missingSymbolRejected,ownedPathMatches:3,moduleVersion:v.versionA,initialValue:v.initialValue,sharedValues:[v.sharedValueB,v.observedByA],survivingValues:[v.survivingValue,v.readSurvivor],retainedReferenceVerified:true,javaCallerRetained:true,observedEvents:v.eventCount,translatedArm64NativeLoaderVerified:true,nativeArm64RuntimeVerified:false,moduleUnmappedAfterLastCloseVerified:false,concurrentLoaderAccessVerified:false,loaderPerformanceVerified:false,translationPerformanceVerified:false,gameNativeModuleTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppLoaderArchiveNegatives(r,prior,nativePrior){
  let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x));const at=(x,path)=>path.reduce((v,k)=>v[k],x);
  const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyArmAppLoaderArchive(copy,prior,nativePrior)}catch(e){err=e}if(!err?.message.startsWith("ARM APP LOADER: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
  const walk=(v,path)=>{
    if(v===null||typeof v!=="object")return;
    if(Array.isArray(v)){
      trial(path,a=>a.push(null));
      for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}
    }else{
      trial(path,a=>a.unexpectedRawField=1);
      for(const k of Object.keys(v))trial(path,a=>delete a[k]);
    }
    for(const [k,x] of Object.entries(v)){
      if(x!==null&&typeof x==="object")walk(x,[...path,k]);
      else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});
    }
  };walk(r,[]);return rejected;
}

const armAppLoaderRecord=JSON.parse(readFileSync(new URL("./evidence/47625439368.json",import.meta.url),"utf8"));
const armAppLoaderArchive=verifyArmAppLoaderArchive(armAppLoaderRecord,armAppSeqpacketRecord,nativeLoaderRecord);
const armAppLoaderNegatives=checkArmAppLoaderArchiveNegatives(armAppLoaderRecord,armAppSeqpacketRecord,nativeLoaderRecord);
// Batch 60: translated ARM64 C11 atomics with independent arithmetic and payload oracle.
function verifyArmAppAtomicArchive(r,prior){
  const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP ATOMIC: "+msg)};
  const equal=(x,y,p)=>{
    if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
    assert(Array.isArray(x)===Array.isArray(y),p);
    const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();
    assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
    for(const k of yk)equal(x[k],y[k],p+"."+k);
  };
  const fields=(ks,v)=>Object.fromEntries(ks.split(" ").map(k=>[k,v]));
  const sourceRevision="4589eec6100c482219cfdbeb7a1f01d469400d44",run=47626318552;
  assert(prior.run===47625439368&&prior.aggregate.guestIdentity.abi==="x86_64"&&prior.aggregate.packageIdentity.elfMachine===183,"translated environment reference");
  const envKeys=["libpulseRepair","emulatorProvisionExitCode","runtimeDiagnostic","emulatorVersion","accelerationUsable","publicSdkInventory","ndkInventory","guestIdentity","translationAdmission","installExitCode","installSuccessMarker","packageAbiQueryExitCode"];
  const env=JSON.parse(JSON.stringify(Object.fromEntries(envKeys.map(k=>[k,prior.aggregate[k]]))));
  const trace=Array.from({length:12},(_,i)=>i+1);
  const hash=g=>{let h=2166136261;for(let i=0;i<512;i++)h=Math.imul(h^((g*83+i*19+Math.floor(i/13)*31)&255),16777619)>>>0;return h};
  const base=0x1fffffc00n,adds=1024,total=adds*2,final=base+BigInt(total);
  const native={machine:183,pointerBytes:8,uidMatches:1,pidMatches:1,tidMatches:1,phaseLockFree:1,counterLockFree:1,failedCas:1,expectedUpdated:1,failedCasUnchanged:1,workerDistinct:1,workerIdentity:1,callerCas:3,workerCas:3,finalPhase:6,callerAdds:adds,workerAdds:adds,uniqueOldValues:total,counterHigh:Number(final>>32n),counterLow:Number(final&0xffffffffn),matches1:512,hash1:hash(1),matches2:512,hash2:hash(2),created:1,joined:1,eventCount:12};
  const expected={run,job:146008469212,sourceRevision,aggregate:{schema:1,evidenceKind:"owned_single_x86_64_app_translated_arm64_native_atomic",run:String(run),sourceRevision,
    ...fields("gameApkBuilt gameApkInstalled privateAssetsUsed externalProbeTargets sharedGameplayVerified physicalPhonePairVerified nativeArm64Verified vulkanPresentationVerified physicalDisplayVerified screenshotsRetained generalMemoryModelVerified actualRmwOverlapVerified atomicPerformanceVerified gameAtomicPathTested rawThreadIdsRetained rawPayloadRetained nativeArmGuestBootVerified translationPerformanceVerified rawProcessIdsRetained",false),
    ...fields("syntheticApkBuilt syntheticApkInstalled nativeAtomicPhasePublicationVerified nativeAtomicCompareExchangeVerified nativeAtomicRmwAccountingVerified appResultObserved probeCompleted translationAdvertisementVerified arm64InstallAttempted installedArm64AbiSelected translatedArm64NativeAtomicVerified",true),
    ...env,packageIdentity:{elfMachine:183,elfClassBits:64,elfType:3,nativeLibraryEntries:1,librarySha256:"e9be122ab776ddd8984ac37383e679c8d9772fb65462dfe4bf35dda112717755",apkSha256:"bab1f88528bb00f6779408ff322afdc9e969bcc82840e20b16e009c4e3fecc21"},
    application:{outcome:"pass",identityVerified:true,libraryLoaded:true,javaCallerRetained:true,native,trace},instrumentationResultCode:-1,outcome:"arm64_app_native_atomic_release_acquire_compare_exchange_rmw_accounting_via_translation_verified"},
    oracleSelfTest:{negativeControlsRejected:97,...fields("oracleSelfTestPassed arm64MachineAndCallerTidRequired x86GuestAndBridgeAdvertisementRequired arm64PackageSelectionRequired failedCasExpectedUpdateRequired releaseAcquireEpochsRequired uniqueRmwReturnsRequired counterCarryAndJoinRequired partialNotPromoted",true)},
    inventorySelfTest:{...fields("inventoryOraclePassed noBundledRetry incompletePackageRejected missingPackageFailureStops initialDataLayoutOraclePassed missingOrAmbiguousDataRejected",true),rawSdkOutputRetained:false}};
  equal(r,expected,"record");
  const a=r.aggregate,app=a.application,v=app.native;
  const actualFinal=(BigInt(v.counterHigh)<<32n)|BigInt(v.counterLow);
  assert(v.machine===a.packageIdentity.elfMachine&&v.pointerBytes*8===a.packageIdentity.elfClassBits&&v.uidMatches===1&&v.pidMatches===1&&v.tidMatches===1&&app.javaCallerRetained&&v.workerDistinct===1&&v.workerIdentity===1&&v.phaseLockFree===1&&v.counterLockFree===1&&v.failedCas===1&&v.expectedUpdated===1&&v.failedCasUnchanged===1&&v.callerCas+v.workerCas===v.finalPhase&&v.callerAdds+v.workerAdds===v.uniqueOldValues&&actualFinal-base===BigInt(v.uniqueOldValues)&&v.counterHigh===2&&v.counterLow===1024&&v.matches1+v.matches2===1024&&v.created===1&&v.joined===1&&app.trace.length===v.eventCount,"atomic accounting");
  return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,uidPidTidMatches:true,distinctWorker:true,lockFreeObjects:2,failedCasExpectedUpdated:true,successfulCas:v.finalPhase,callerAdds:v.callerAdds,workerAdds:v.workerAdds,uniqueOldValues:v.uniqueOldValues,counterHigh:v.counterHigh,counterLow:v.counterLow,carryVerified:true,exactByteComparisons:v.matches1+v.matches2,checksums:[v.hash1,v.hash2],joined:true,javaCallerRetained:true,observedEvents:v.eventCount,translatedArm64NativeAtomicVerified:true,nativeArm64RuntimeVerified:false,generalMemoryModelVerified:false,actualRmwOverlapVerified:false,atomicPerformanceVerified:false,translationPerformanceVerified:false,gameAtomicPathTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppAtomicArchiveNegatives(r,prior){
  let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x));const at=(x,path)=>path.reduce((v,k)=>v[k],x);
  const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyArmAppAtomicArchive(copy,prior)}catch(e){err=e}if(!err?.message.startsWith("ARM APP ATOMIC: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
  const walk=(v,path)=>{
    if(v===null||typeof v!=="object")return;
    if(Array.isArray(v)){
      trial(path,a=>a.push(null));
      for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}
    }else{
      trial(path,a=>a.unexpectedRawField=1);
      for(const k of Object.keys(v))trial(path,a=>delete a[k]);
    }
    for(const [k,x] of Object.entries(v)){
      if(x!==null&&typeof x==="object")walk(x,[...path,k]);
      else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});
    }
  };walk(r,[]);return rejected;
}

const armAppAtomicRecord=JSON.parse(readFileSync(new URL("./evidence/47626318552.json",import.meta.url),"utf8"));
const armAppAtomicArchive=verifyArmAppAtomicArchive(armAppAtomicRecord,armAppLoaderRecord);
const armAppAtomicNegatives=checkArmAppAtomicArchiveNegatives(armAppAtomicRecord,armAppLoaderRecord);
// Batch 61: translated ARM64 C++ unwind with bounded ordered scope accounting.
function verifyArmAppCppUnwindArchive(r,prior){
  const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP CPP UNWIND: "+msg)};
  const equal=(x,y,p)=>{
    if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
    assert(Array.isArray(x)===Array.isArray(y),p);
    const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();
    assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
    for(const k of yk)equal(x[k],y[k],p+"."+k);
  };
  const fields=(ks,v)=>Object.fromEntries(ks.split(" ").map(k=>[k,v]));
  const sourceRevision="da84bd47b297aab3c19b4c702e9df01f51cc04a7",run=47627208150;
  assert(prior.run===47626318552&&prior.aggregate.guestIdentity.abi==="x86_64"&&prior.aggregate.packageIdentity.elfMachine===183,"translated environment reference");
  const envKeys=["libpulseRepair","emulatorProvisionExitCode","runtimeDiagnostic","emulatorVersion","accelerationUsable","publicSdkInventory","ndkInventory","guestIdentity","translationAdmission","installExitCode","installSuccessMarker","packageAbiQueryExitCode"];
  const env=JSON.parse(JSON.stringify(Object.fromEntries(envKeys.map(k=>[k,prior.aggregate[k]]))));
  const trace=Array.from({length:16},(_,i)=>i+1);
  const native={machine:183,pointerBytes:8,uidMatches:1,pidMatches:1,tidMatches:1,entryDepthZero:1,guardsConstructed:4,guardsDestroyed:4,unwindDestructors:2,normalDestructors:2,peakLiveGuards:3,liveGuardsAfter:0,throwSites:1,middleCatches:1,rethrows:1,outerCatches:1,typedRttiMatch:1,sameExceptionObject:1,exceptionCode:6101,whatMatches:2,catchDepthZero:2,recoveryValue:73,exitDepthZero:1,callerRetained:1,eventCount:16};
  const expected={run,job:146011278703,sourceRevision,aggregate:{schema:1,evidenceKind:"owned_single_x86_64_app_translated_arm64_native_cppunwind",run:String(run),sourceRevision,
    ...fields("gameApkBuilt gameApkInstalled privateAssetsUsed externalProbeTargets sharedGameplayVerified physicalPhonePairVerified nativeArm64Verified vulkanPresentationVerified physicalDisplayVerified screenshotsRetained crossLibraryExceptionVerified crossJniExceptionVerified generalCppAbiVerified unwindPerformanceVerified gameCppExceptionPathTested rawThreadIdsRetained rawExceptionDetailsRetained nativeArmGuestBootVerified translationPerformanceVerified rawProcessIdsRetained",false),
    ...fields("syntheticApkBuilt syntheticApkInstalled nativeCppUnwindTypedRethrowVerified nativeCppUnwindGuardRetirementVerified nativeCppUnwindNormalRecoveryVerified appResultObserved probeCompleted translationAdvertisementVerified arm64InstallAttempted installedArm64AbiSelected translatedArm64NativeCppUnwindVerified",true),
    ...env,packageIdentity:{elfMachine:183,elfClassBits:64,elfType:3,nativeLibraryEntries:1,noSharedCppRuntimeDependency:true,exceptionTablesPresent:true,librarySha256:"7dd0640a99a1553bcb8b6d74c5301b9e38ac0bf12ab32b30b77701b80f4bff25",apkSha256:"394aac0a608046e5faa60fc6b4dc8d7ab445b6dbf1a168c7db829f109e108693"},
    application:{outcome:"pass",identityVerified:true,libraryLoaded:true,javaCallerRetained:true,native,trace},instrumentationResultCode:-1,outcome:"arm64_app_native_cppunwind_typed_rethrow_scope_retirement_normal_recovery_via_translation_verified"},
    oracleSelfTest:{negativeControlsRejected:101,...fields("oracleSelfTestPassed arm64MachineAndCallerTidRequired x86GuestAndBridgeAdvertisementRequired arm64PackageSelectionRequired typedNestedRethrowRequired sameExceptionObjectRequired unwindAndNormalDestructorOrderRequired recoveryAndCallerRequired partialNotPromoted",true)},
    inventorySelfTest:{...fields("inventoryOraclePassed noBundledRetry incompletePackageRejected missingPackageFailureStops initialDataLayoutOraclePassed missingOrAmbiguousDataRejected",true),rawSdkOutputRetained:false}};
  equal(r,expected,"record");
  const a=r.aggregate,app=a.application,v=app.native,p=a.packageIdentity;
  // Reconstruct bounded scope-lifetime accounting from the ordered event contract.
  let live=0,peak=0,constructed=0,destroyed=0,unwind=0,normal=0;
  for(const e of app.trace){
    if([2,3,4,11].includes(e)){constructed++;live++;peak=Math.max(peak,live)}
    if([6,9,13,15].includes(e)){assert(live>0,"scope underflow");destroyed++;live--;if(e===6||e===9)unwind++;else normal++}
  }
  assert(v.machine===p.elfMachine&&v.pointerBytes*8===p.elfClassBits&&p.noSharedCppRuntimeDependency&&p.exceptionTablesPresent&&v.uidMatches===1&&v.pidMatches===1&&v.tidMatches===1&&v.callerRetained===1&&app.javaCallerRetained&&constructed===v.guardsConstructed&&destroyed===v.guardsDestroyed&&unwind===v.unwindDestructors&&normal===v.normalDestructors&&peak===v.peakLiveGuards&&live===v.liveGuardsAfter&&v.entryDepthZero===1&&v.exitDepthZero===1&&v.middleCatches+v.outerCatches===v.whatMatches&&v.whatMatches===v.catchDepthZero&&v.throwSites===v.rethrows&&v.sameExceptionObject===1&&v.typedRttiMatch===1&&v.recoveryValue===37+36&&app.trace.length===v.eventCount,"scope and exception accounting");
  return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,uidPidTidMatches:true,noSharedCppRuntimeDependency:true,exceptionTablesPresent:true,guardsConstructed:constructed,guardsDestroyed:destroyed,unwindDestructors:unwind,normalDestructors:normal,peakLiveGuards:peak,liveGuardsAfter:live,throwSites:v.throwSites,rethrows:v.rethrows,catches:v.middleCatches+v.outerCatches,typedRttiMatch:true,sameExceptionObject:true,zeroDepthAtCatches:true,recoveryValue:v.recoveryValue,javaCallerRetained:true,observedEvents:v.eventCount,translatedArm64NativeCppUnwindVerified:true,nativeArm64RuntimeVerified:false,crossLibraryExceptionVerified:false,crossJniExceptionVerified:false,generalCppAbiVerified:false,unwindPerformanceVerified:false,translationPerformanceVerified:false,gameCppExceptionPathTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppCppUnwindArchiveNegatives(r,prior){
  let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x));const at=(x,path)=>path.reduce((v,k)=>v[k],x);
  const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyArmAppCppUnwindArchive(copy,prior)}catch(e){err=e}if(!err?.message.startsWith("ARM APP CPP UNWIND: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
  const walk=(v,path)=>{
    if(v===null||typeof v!=="object")return;
    if(Array.isArray(v)){
      trial(path,a=>a.push(null));
      for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}
    }else{
      trial(path,a=>a.unexpectedRawField=1);
      for(const k of Object.keys(v))trial(path,a=>delete a[k]);
    }
    for(const [k,x] of Object.entries(v)){
      if(x!==null&&typeof x==="object")walk(x,[...path,k]);
      else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});
    }
  };walk(r,[]);return rejected;
}

const armAppCppUnwindRecord=JSON.parse(readFileSync(new URL("./evidence/47627208150.json",import.meta.url),"utf8"));
const armAppCppUnwindArchive=verifyArmAppCppUnwindArchive(armAppCppUnwindRecord,armAppAtomicRecord);
const armAppCppUnwindNegatives=checkArmAppCppUnwindArchiveNegatives(armAppCppUnwindRecord,armAppAtomicRecord);
// Batch 62: translated ARM64 pthread key destructor and serial lifetime accounting.
function verifyArmAppTsdArchive(r,prior){
  const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP TSD: "+msg)};
  const equal=(x,y,p)=>{
    if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
    assert(Array.isArray(x)===Array.isArray(y),p);
    const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();
    assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
    for(const k of yk)equal(x[k],y[k],p+"."+k);
  };
  const fields=(ks,v)=>Object.fromEntries(ks.split(" ").map(k=>[k,v]));
  const sourceRevision="5292827452c7c3368b1855166135bc17e82dcc6e",run=47628057667;
  assert(prior.run===47627208150&&prior.aggregate.guestIdentity.abi==="x86_64"&&prior.aggregate.packageIdentity.elfMachine===183,"translated environment reference");
  const envKeys=["libpulseRepair","emulatorProvisionExitCode","runtimeDiagnostic","emulatorVersion","accelerationUsable","publicSdkInventory","ndkInventory","guestIdentity","translationAdmission","installExitCode","installSuccessMarker","packageAbiQueryExitCode"];
  const env=JSON.parse(JSON.stringify(Object.fromEntries(envKeys.map(k=>[k,prior.aggregate[k]]))));
  env.publicSdkInventory.availableGiBAtStart=87;
  const trace=Array.from({length:18},(_,i)=>i+1);
  const native={machine:183,pointerBytes:8,uidMatches:1,pidMatches:1,tidMatches:1,keyCreated:1,callerInitialNull:1,callerSet:1,callerIsolationReads:3,workersCreated:2,workersJoined:2,workerDistinct:2,workerIdentity:2,workerInitialNull:2,workerSetReadbacks:2,workerReturnArmed:2,destructorCalls:4,destructorEntryNull:4,destructorOwnerMatches:4,destructorRearmed:2,rearmReadbacks:2,finalDestructorPasses:2,callerDestructorCalls:0,callerCleared:1,keyDeleted:1,callerRetained:1,eventCount:18};
  const expected={run,job:146013966018,sourceRevision,aggregate:{schema:1,evidenceKind:"owned_single_x86_64_app_translated_arm64_native_tsd",run:String(run),sourceRevision,
    ...fields("gameApkBuilt gameApkInstalled privateAssetsUsed externalProbeTargets sharedGameplayVerified physicalPhonePairVerified nativeArm64Verified vulkanPresentationVerified physicalDisplayVerified screenshotsRetained concurrentWorkersVerified cppThreadLocalVerified jniWorkerAttachmentVerified tsdPerformanceVerified gameTsdPathTested rawThreadIdsRetained rawTokenAddressesRetained nativeArmGuestBootVerified translationPerformanceVerified rawProcessIdsRetained",false),
    ...fields("syntheticApkBuilt syntheticApkInstalled nativeTsdWorkerIsolationVerified nativeTsdExitDestructorRearmVerified nativeTsdCallerCleanupVerified appResultObserved probeCompleted translationAdvertisementVerified arm64InstallAttempted installedArm64AbiSelected translatedArm64NativeTsdVerified",true),
    ...env,packageIdentity:{elfMachine:183,elfClassBits:64,elfType:3,nativeLibraryEntries:1,librarySha256:"2a09f2468aca30ba0c46b767a8554fc93940cad2203e2b904a4f2ccb16cd8565",apkSha256:"794c92ee61ecea2bdb22ace535e224d0195dfab2cac546e6c5a781fbbec34917"},
    application:{outcome:"pass",identityVerified:true,libraryLoaded:true,javaCallerRetained:true,native,trace},instrumentationResultCode:-1,outcome:"arm64_app_native_tsd_worker_isolation_exit_destructor_rearm_caller_cleanup_via_translation_verified"},
    oracleSelfTest:{negativeControlsRejected:109,...fields("oracleSelfTestPassed arm64MachineAndCallerTidRequired x86GuestAndBridgeAdvertisementRequired arm64PackageSelectionRequired workerFreshValuesRequired destructorClearAndRearmRequired joinAndCallerIsolationRequired clearBeforeKeyDeleteRequired partialNotPromoted",true)},
    inventorySelfTest:{...fields("inventoryOraclePassed noBundledRetry incompletePackageRejected missingPackageFailureStops initialDataLayoutOraclePassed missingOrAmbiguousDataRejected",true),rawSdkOutputRetained:false}};
  equal(r,expected,"record");
  const a=r.aggregate,app=a.application,v=app.native,p=a.packageIdentity;
  let created=0,joined=0,live=0,rearms=0,finals=0,callerReads=0;
  for(const e of app.trace){
    if(e===2)callerReads++;
    if(e===3||e===10){assert(live===0,"serial worker");created++;live++}
    if(e===7||e===14){assert(live===1,"rearm within worker");rearms++}
    if(e===8||e===15){assert(live===1,"final destructor within worker");finals++}
    if(e===9||e===16){assert(live===1&&rearms===created&&finals===created,"join after both destructor passes");joined++;live--;callerReads++}
    if(e===17||e===18)assert(live===0&&created===joined,"caller cleanup after joins");
  }
  assert(v.machine===p.elfMachine&&v.pointerBytes*8===p.elfClassBits&&v.uidMatches===1&&v.pidMatches===1&&v.tidMatches===1&&v.callerRetained===1&&app.javaCallerRetained&&created===v.workersCreated&&joined===v.workersJoined&&live===0&&rearms===v.destructorRearmed&&finals===v.finalDestructorPasses&&callerReads===v.callerIsolationReads&&v.destructorCalls===rearms+finals&&v.destructorEntryNull===v.destructorCalls&&v.destructorOwnerMatches===v.destructorCalls&&v.workerInitialNull===created&&v.workerSetReadbacks===created&&v.workerReturnArmed===created&&v.workerDistinct===created&&v.workerIdentity===created&&v.rearmReadbacks===rearms&&v.callerDestructorCalls===0&&v.callerCleared===1&&v.keyDeleted===1&&app.trace.length===v.eventCount,"thread-specific lifecycle accounting");
  return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,uidPidTidMatches:true,workersCreated:created,workersJoined:joined,workerInitialNull:v.workerInitialNull,callerIsolationReads:callerReads,destructorCalls:v.destructorCalls,destructorEntryNull:v.destructorEntryNull,destructorOwnerMatches:v.destructorOwnerMatches,destructorRearms:rearms,finalDestructorPasses:finals,callerDestructorCalls:0,keyDeleted:true,javaCallerRetained:true,observedEvents:v.eventCount,translatedArm64NativeTsdVerified:true,nativeArm64RuntimeVerified:false,concurrentWorkersVerified:false,cppThreadLocalVerified:false,jniWorkerAttachmentVerified:false,tsdPerformanceVerified:false,translationPerformanceVerified:false,gameTsdPathTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppTsdArchiveNegatives(r,prior){
  let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x));const at=(x,path)=>path.reduce((v,k)=>v[k],x);
  const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyArmAppTsdArchive(copy,prior)}catch(e){err=e}if(!err?.message.startsWith("ARM APP TSD: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
  const walk=(v,path)=>{
    if(v===null||typeof v!=="object")return;
    if(Array.isArray(v)){
      trial(path,a=>a.push(null));
      for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}
    }else{
      trial(path,a=>a.unexpectedRawField=1);
      for(const k of Object.keys(v))trial(path,a=>delete a[k]);
    }
    for(const [k,x] of Object.entries(v)){
      if(x!==null&&typeof x==="object")walk(x,[...path,k]);
      else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});
    }
  };walk(r,[]);return rejected;
}

const armAppTsdRecord=JSON.parse(readFileSync(new URL("./evidence/47628057667.json",import.meta.url),"utf8"));
const armAppTsdArchive=verifyArmAppTsdArchive(armAppTsdRecord,armAppCppUnwindRecord);
const armAppTsdNegatives=checkArmAppTsdArchiveNegatives(armAppTsdRecord,armAppCppUnwindRecord);
// Batch 63 attempt 1: preserve pre-boot build failure without promoting runtime.
function verifyArmAppHeapBuildFailureArchive(r,prior){
  const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP HEAP BUILD FAILURE: "+msg)};
  const equal=(x,y,p)=>{
    if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
    assert(Array.isArray(x)===Array.isArray(y),p);
    const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();
    assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
    for(const k of yk)equal(x[k],y[k],p+"."+k);
  };
  const fields=(ks,v)=>Object.fromEntries(ks.split(" ").map(k=>[k,v]));
  const sourceRevision="73c7f5a57f6369f9b324364b614c7dd9d29bab39",run=47628942010;
  assert(prior.run===47628057667&&prior.aggregate.guestIdentity.abi==="x86_64"&&prior.aggregate.packageIdentity.elfMachine===183,"previous admission reference");
  const envKeys=["libpulseRepair","emulatorProvisionExitCode","runtimeDiagnostic","emulatorVersion","accelerationUsable","publicSdkInventory","ndkInventory"];
  const env=JSON.parse(JSON.stringify(Object.fromEntries(envKeys.map(k=>[k,prior.aggregate[k]]))));
  env.publicSdkInventory.availableGiBAtStart=83;
  const expected={run,job:146016751359,sourceRevision,aggregate:{schema:1,evidenceKind:"owned_single_x86_64_app_translated_arm64_native_heap",run:String(run),sourceRevision,
    ...fields("gameApkBuilt gameApkInstalled privateAssetsUsed externalProbeTargets sharedGameplayVerified physicalPhonePairVerified nativeArm64Verified vulkanPresentationVerified physicalDisplayVerified screenshotsRetained syntheticApkBuilt syntheticApkInstalled nativeHeapZeroInitializationVerified nativeHeapAlignmentVerified nativeHeapResizePreservationVerified nativeHeapIndependentRetirementVerified reallocMovementVerified forcedAllocationFailureVerified heapConcurrencyVerified allocatorInternalsVerified heapPerformanceVerified gameHeapPathTested rawHeapAddressesRetained rawPayloadRetained appResultObserved probeCompleted translationAdvertisementVerified arm64InstallAttempted installedArm64AbiSelected translatedArm64NativeHeapVerified nativeArmGuestBootVerified translationPerformanceVerified rawProcessIdsRetained",false),
    ...env,failureStage:"synthetic_native_heap_build",outcome:"command_nonzero"},
    oracleSelfTest:{negativeControlsRejected:129,...fields("oracleSelfTestPassed arm64MachineAndCallerTidRequired x86GuestAndBridgeAdvertisementRequired arm64PackageSelectionRequired callocZeroRequired alignmentAndInvalidAlignmentRequired resizePrefixAndIndependentAllocationRequired exactByteAccountingAndRetirementRequired partialNotPromoted",true)},
    inventorySelfTest:{...fields("inventoryOraclePassed noBundledRetry incompletePackageRejected missingPackageFailureStops initialDataLayoutOraclePassed missingOrAmbiguousDataRejected",true),rawSdkOutputRetained:false}};
  equal(r,expected,"record");
  const a=r.aggregate;
  assert(!a.syntheticApkBuilt&&!a.syntheticApkInstalled&&!a.appResultObserved&&!a.probeCompleted&&!a.translatedArm64NativeHeapVerified&&!Object.hasOwn(a,"packageIdentity")&&!Object.hasOwn(a,"guestIdentity")&&!Object.hasOwn(a,"application"),"no runtime promotion");
  return {archivedRecordsChecked:1,run,failedAt:a.failureStage,outcome:a.outcome,sdkInventoryAdmitted:true,ndkInventoryAdmitted:true,syntheticApkBuilt:false,syntheticApkInstalled:false,guestObserved:false,applicationObserved:false,translatedArm64NativeHeapVerified:false,nativeArm64RuntimeVerified:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppHeapBuildFailureArchiveNegatives(r,prior){
  let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x));const at=(x,path)=>path.reduce((v,k)=>v[k],x);
  const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyArmAppHeapBuildFailureArchive(copy,prior)}catch(e){err=e}if(!err?.message.startsWith("ARM APP HEAP BUILD FAILURE: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
  const walk=(v,path)=>{
    if(v===null||typeof v!=="object")return;
    if(Array.isArray(v)){
      trial(path,a=>a.push(null));
      for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}
    }else{
      trial(path,a=>a.unexpectedRawField=1);
      for(const k of Object.keys(v))trial(path,a=>delete a[k]);
    }
    for(const [k,x] of Object.entries(v)){
      if(x!==null&&typeof x==="object")walk(x,[...path,k]);
      else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});
    }
  };walk(r,[]);
  for(const [key,value] of [["application",{outcome:"pass"}],["packageIdentity",{elfMachine:183}],["guestIdentity",{abi:"x86_64"}],["instrumentationResultCode",-1]])trial(["aggregate"],a=>a[key]=value);
  return rejected;
}

const armAppHeapBuildFailureRecord=JSON.parse(readFileSync(new URL("./evidence/47628942010.json",import.meta.url),"utf8"));
const armAppHeapBuildFailureArchive=verifyArmAppHeapBuildFailureArchive(armAppHeapBuildFailureRecord,armAppTsdRecord);
const armAppHeapBuildFailureNegatives=checkArmAppHeapBuildFailureArchiveNegatives(armAppHeapBuildFailureRecord,armAppTsdRecord);
// Batch 63: corrected heap probe; retain original build failure separately.
function verifyArmAppHeapArchive(r,prior,failed){
  const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP HEAP: "+msg)};
  const equal=(x,y,p)=>{
    if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
    assert(Array.isArray(x)===Array.isArray(y),p);
    const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();
    assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
    for(const k of yk)equal(x[k],y[k],p+"."+k);
  };
  const fields=(ks,v)=>Object.fromEntries(ks.split(" ").map(k=>[k,v]));
  const sourceRevision="8b8dd920d7011186986489b7f2650a505dc4e232",run=47629741212;
  assert(prior.run===47628057667&&prior.aggregate.guestIdentity.abi==="x86_64"&&prior.aggregate.packageIdentity.elfMachine===183,"translated environment reference");
  assert(failed.run===47628942010&&failed.sourceRevision==="73c7f5a57f6369f9b324364b614c7dd9d29bab39"&&failed.aggregate.failureStage==="synthetic_native_heap_build"&&!failed.aggregate.appResultObserved&&!failed.aggregate.syntheticApkBuilt,"preserved failed build");
  const envKeys=["libpulseRepair","emulatorProvisionExitCode","runtimeDiagnostic","emulatorVersion","accelerationUsable","publicSdkInventory","ndkInventory","guestIdentity","translationAdmission","installExitCode","installSuccessMarker","packageAbiQueryExitCode"];
  const env=JSON.parse(JSON.stringify(Object.fromEntries(envKeys.map(k=>[k,prior.aggregate[k]]))));
  env.publicSdkInventory.availableGiBAtStart=83;
  const trace=Array.from({length:15},(_,i)=>i+1);
  const hash=(g,n)=>{let h=2166136261;for(let i=0;i<n;i++)h=Math.imul(h^((g*59+i*23+Math.floor(i/17)*37)&255),16777619)>>>0;return h};
  const reads=[["aInitial",1,323],["bInitial",2,513],["aGrowPrefix",1,323],["bAfterGrow",2,513],["aGrown",3,1001],["aShrinkPrefix",3,127],["bAfterShrink",2,513],["bAfterAFree",2,513]];
  const byteWrites=323+513+1001,byteComparisons=323+reads.reduce((sum,x)=>sum+x[2],0);
  const native={machine:183,pointerBytes:8,uidMatches:1,pidMatches:1,tidMatches:1,callocCreated:1,zeroMatches:17*19,aInitialBytes:17*19,invalidAlignmentRejected:1,invalidOutputUnchanged:1,alignedCreated:1,alignment:256,alignmentVerified:1,bBytes:513,growSucceeded:1,aGrownBytes:1001,shrinkSucceeded:1,aShrunkBytes:127,...Object.fromEntries(reads.flatMap(([name,g,n])=>[[name+"Matches",n],[name+"Hash",hash(g,n)]])),totalBytesWritten:byteWrites,totalByteComparisons:byteComparisons,aFreed:1,bFreed:1,callerRetained:1,eventCount:15};
  const expected={run,job:146019287766,sourceRevision,aggregate:{schema:1,evidenceKind:"owned_single_x86_64_app_translated_arm64_native_heap",run:String(run),sourceRevision,
    ...fields("gameApkBuilt gameApkInstalled privateAssetsUsed externalProbeTargets sharedGameplayVerified physicalPhonePairVerified nativeArm64Verified vulkanPresentationVerified physicalDisplayVerified screenshotsRetained reallocMovementVerified forcedAllocationFailureVerified heapConcurrencyVerified allocatorInternalsVerified heapPerformanceVerified gameHeapPathTested rawHeapAddressesRetained rawPayloadRetained nativeArmGuestBootVerified translationPerformanceVerified rawProcessIdsRetained",false),
    ...fields("syntheticApkBuilt syntheticApkInstalled nativeHeapZeroInitializationVerified nativeHeapAlignmentVerified nativeHeapResizePreservationVerified nativeHeapIndependentRetirementVerified appResultObserved probeCompleted translationAdvertisementVerified arm64InstallAttempted installedArm64AbiSelected translatedArm64NativeHeapVerified",true),
    ...env,packageIdentity:{elfMachine:183,elfClassBits:64,elfType:3,nativeLibraryEntries:1,librarySha256:"abde2ad9cf49628128d77c6f6da4c15af46d056b205f967e7026c55bb2fb3d2c",apkSha256:"e4f08126f5df111c9b3b17616de22e712e904f640622f565ac3cb44d95a707ac"},
    application:{outcome:"pass",identityVerified:true,libraryLoaded:true,javaCallerRetained:true,native,trace},instrumentationResultCode:-1,outcome:"arm64_app_native_heap_zero_alignment_resize_prefix_independent_retirement_via_translation_verified"},
    oracleSelfTest:{negativeControlsRejected:130,...fields("oracleSelfTestPassed arm64MachineAndCallerTidRequired x86GuestAndBridgeAdvertisementRequired arm64PackageSelectionRequired callocZeroRequired alignmentAndInvalidAlignmentRequired resizePrefixAndIndependentAllocationRequired exactByteAccountingAndRetirementRequired enumNamespaceCollisionRejected partialNotPromoted",true)},
    inventorySelfTest:{...fields("inventoryOraclePassed noBundledRetry incompletePackageRejected missingPackageFailureStops initialDataLayoutOraclePassed missingOrAmbiguousDataRejected",true),rawSdkOutputRetained:false}};
  equal(r,expected,"record");
  const a=r.aggregate,app=a.application,v=app.native,p=a.packageIdentity;
  assert(v.machine===p.elfMachine&&v.pointerBytes*8===p.elfClassBits&&v.uidMatches===1&&v.pidMatches===1&&v.tidMatches===1&&v.callerRetained===1&&app.javaCallerRetained&&v.zeroMatches===v.aInitialBytes&&v.aInitialBytes<v.aGrownBytes&&v.aShrunkBytes<v.aGrownBytes&&v.invalidAlignmentRejected===1&&v.invalidOutputUnchanged===1&&v.alignment===256&&v.alignmentVerified===1&&v.aInitialMatches===v.aGrowPrefixMatches&&v.aInitialHash===v.aGrowPrefixHash&&v.aGrownMatches===v.aGrownBytes&&v.aShrinkPrefixMatches===v.aShrunkBytes&&["bInitial","bAfterGrow","bAfterShrink","bAfterAFree"].every(n=>v[n+"Matches"]===v.bBytes&&v[n+"Hash"]===v.bInitialHash)&&v.totalBytesWritten===v.aInitialBytes+v.bBytes+v.aGrownBytes&&v.totalByteComparisons===v.zeroMatches+reads.reduce((s,[n])=>s+v[n+"Matches"],0)&&v.callocCreated+v.alignedCreated===v.aFreed+v.bFreed&&app.trace.length===v.eventCount&&r.oracleSelfTest.negativeControlsRejected===failed.oracleSelfTest.negativeControlsRejected+1,"heap accounting and preserved acceptance");
  return {archivedRecordsChecked:1,run,priorBuildFailureRun:failed.run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,uidPidTidMatches:true,zeroInitializedBytes:v.zeroMatches,invalidAlignmentRejected:true,alignment:v.alignment,initialBytes:v.aInitialBytes,grownBytes:v.aGrownBytes,shrunkBytes:v.aShrunkBytes,independentBytes:v.bBytes,byteWrites:v.totalBytesWritten,byteComparisons:v.totalByteComparisons,checksums:reads.map(([n])=>v[n+"Hash"]),allocationsFreed:v.aFreed+v.bFreed,javaCallerRetained:true,observedEvents:v.eventCount,enumNamespaceCollisionRejected:true,translatedArm64NativeHeapVerified:true,nativeArm64RuntimeVerified:false,reallocMovementVerified:false,forcedAllocationFailureVerified:false,heapConcurrencyVerified:false,heapPerformanceVerified:false,translationPerformanceVerified:false,gameHeapPathTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppHeapArchiveNegatives(r,prior,failed){
  let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x));const at=(x,path)=>path.reduce((v,k)=>v[k],x);
  const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyArmAppHeapArchive(copy,prior,failed)}catch(e){err=e}if(!err?.message.startsWith("ARM APP HEAP: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
  const walk=(v,path)=>{
    if(v===null||typeof v!=="object")return;
    if(Array.isArray(v)){
      trial(path,a=>a.push(null));
      for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}
    }else{
      trial(path,a=>a.unexpectedRawField=1);
      for(const k of Object.keys(v))trial(path,a=>delete a[k]);
    }
    for(const [k,x] of Object.entries(v)){
      if(x!==null&&typeof x==="object")walk(x,[...path,k]);
      else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});
    }
  };walk(r,[]);
  return rejected;
}

const armAppHeapRecord=JSON.parse(readFileSync(new URL("./evidence/47629741212.json",import.meta.url),"utf8"));
const armAppHeapArchive=verifyArmAppHeapArchive(armAppHeapRecord,armAppTsdRecord,armAppHeapBuildFailureRecord);
const armAppHeapNegatives=checkArmAppHeapArchiveNegatives(armAppHeapRecord,armAppTsdRecord,armAppHeapBuildFailureRecord);
// Batch 64: strict bounded zlib terminal acceptance and reset accounting.
function verifyArmAppZlibArchive(r,prior){
  const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP ZLIB: "+msg)};
  const equal=(x,y,p)=>{
    if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
    assert(Array.isArray(x)===Array.isArray(y),p);
    const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();
    assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
    for(const k of yk)equal(x[k],y[k],p+"."+k);
  };
  const fields=(ks,v)=>Object.fromEntries(ks.split(" ").map(k=>[k,v]));
  const sourceRevision="8dcf01fc72a7f2e1b6d78e8818640d8ff822d33a",run=47630720936;
  assert(prior.run===47629741212&&prior.aggregate.guestIdentity.abi==="x86_64"&&prior.aggregate.packageIdentity.elfMachine===183,"translated environment reference");
  const envKeys=["libpulseRepair","emulatorProvisionExitCode","runtimeDiagnostic","emulatorVersion","accelerationUsable","publicSdkInventory","ndkInventory","guestIdentity","translationAdmission","installExitCode","installSuccessMarker","packageAbiQueryExitCode"];
  const env=JSON.parse(JSON.stringify(Object.fromEntries(envKeys.map(k=>[k,prior.aggregate[k]]))));
  const trace=Array.from({length:16},(_,i)=>i+1);
  const hash=g=>{let h=2166136261;for(let i=0;i<1024;i++)h=Math.imul(h^((g*41+(i%32)*7+Math.floor(i/256)*13)&255),16777619)>>>0;return h};
  const reads=[["aComplete",1],["aTruncated",1],["aCorrupt",1],["bComplete",2]];
  const native={machine:183,pointerBytes:8,uidMatches:1,pidMatches:1,tidMatches:1,compressedStreams:2,boundedCompressedStreams:2,inflateInitialized:1,decodeAttempts:4,inputChunkedAttempts:4,outputChunkedAttempts:4,completeStreams:2,truncatedRejected:1,badChecksumRejected:1,resetCalls:3,resetTotalsZero:3,acceptedPayloads:2,rejectedPayloads:2,...Object.fromEntries(reads.flatMap(([name,g])=>[[name+"Matches",1024],[name+"Hash",hash(g)]])),allInputConsumed:4,tailChecks:4,tailByteComparisons:4*32,totalByteComparisons:4*1024,inflateEnded:1,callerRetained:1,eventCount:16};
  const expected={run,job:146022421969,sourceRevision,aggregate:{schema:1,evidenceKind:"owned_single_x86_64_app_translated_arm64_native_zlib",run:String(run),sourceRevision,
    ...fields("gameApkBuilt gameApkInstalled privateAssetsUsed externalProbeTargets sharedGameplayVerified physicalPhonePairVerified nativeArm64Verified vulkanPresentationVerified physicalDisplayVerified screenshotsRetained externalCompressedInputTested arbitraryDeflateStreamsVerified gzipOrRawDeflateVerified zlibPerformanceVerified gameCompressedAssetsTested rawCompressedBytesRetained rawPayloadRetained nativeArmGuestBootVerified translationPerformanceVerified rawProcessIdsRetained",false),
    ...fields("syntheticApkBuilt syntheticApkInstalled nativeZlibCompleteStreamsVerified nativeZlibInvalidTrailerRejectionVerified nativeZlibResetRecoveryVerified nativeZlibBoundedOutputVerified appResultObserved probeCompleted translationAdvertisementVerified arm64InstallAttempted installedArm64AbiSelected translatedArm64NativeZlibVerified",true),
    ...env,packageIdentity:{elfMachine:183,elfClassBits:64,elfType:3,nativeLibraryEntries:1,zlibDependencyVerified:true,librarySha256:"b8ece5dac00d477318759bdbec05f927873d84dc66766f7c87438f27a8f3ac2e",apkSha256:"61a254ed226860aba7259142787b485677eca8bb02bfa756fa994128c8ecc458"},
    application:{outcome:"pass",identityVerified:true,libraryLoaded:true,javaCallerRetained:true,native,trace},instrumentationResultCode:-1,outcome:"arm64_app_native_zlib_complete_truncated_checksum_rejection_reset_recovery_via_translation_verified"},
    oracleSelfTest:{negativeControlsRejected:118,...fields("oracleSelfTestPassed arm64MachineAndCallerTidRequired x86GuestAndBridgeAdvertisementRequired arm64PackageSelectionRequired completeStreamEndRequired truncatedAndBadChecksumRejected freshResetAndPayloadIdentityRequired boundedChunksAndTailRequired enumNamespaceCollisionRejected partialNotPromoted",true)},
    inventorySelfTest:{...fields("inventoryOraclePassed noBundledRetry incompletePackageRejected missingPackageFailureStops initialDataLayoutOraclePassed missingOrAmbiguousDataRejected",true),rawSdkOutputRetained:false}};
  equal(r,expected,"record");
  const a=r.aggregate,app=a.application,v=app.native,p=a.packageIdentity;
  let attempts=0,complete=0,rejected=0,resets=0,live=0;
  for(const e of app.trace){
    if(e===4){assert(live===0,"initialization");live=1}
    if([5,7,10,13].includes(e)){assert(live===1&&resets===attempts,"fresh stream");attempts++;if(e===5||e===13)complete++;else rejected++}
    if([6,9,12].includes(e)){assert(live===1&&resets+1===attempts,"reset after attempt");resets++}
    if(e===15){assert(live===1&&attempts===4,"end after all attempts");live=0}
  }
  assert(v.machine===p.elfMachine&&v.pointerBytes*8===p.elfClassBits&&v.uidMatches===1&&v.pidMatches===1&&v.tidMatches===1&&v.callerRetained===1&&app.javaCallerRetained&&p.zlibDependencyVerified&&v.compressedStreams===v.boundedCompressedStreams&&v.inflateInitialized===v.inflateEnded&&live===0&&attempts===v.decodeAttempts&&complete===v.completeStreams&&complete===v.acceptedPayloads&&rejected===v.rejectedPayloads&&v.truncatedRejected+v.badChecksumRejected===rejected&&v.resetCalls===resets&&v.resetTotalsZero===resets&&v.inputChunkedAttempts===attempts&&v.outputChunkedAttempts===attempts&&v.allInputConsumed===attempts&&v.tailChecks===attempts&&v.tailByteComparisons===attempts*32&&v.totalByteComparisons===reads.reduce((s,[n])=>s+v[n+"Matches"],0)&&v.aCompleteHash===v.aTruncatedHash&&v.aCompleteHash===v.aCorruptHash&&v.aCompleteHash!==v.bCompleteHash&&app.trace.length===v.eventCount,"terminal acceptance and bounded stream accounting");
  return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,uidPidTidMatches:true,zlibDependencyVerified:true,decodeAttempts:attempts,completeStreams:complete,rejectedStreams:rejected,truncatedRejected:v.truncatedRejected,badChecksumRejected:v.badChecksumRejected,resetCalls:resets,byteComparisons:v.totalByteComparisons,tailByteComparisons:v.tailByteComparisons,checksums:reads.map(([n])=>v[n+"Hash"]),javaCallerRetained:true,observedEvents:v.eventCount,translatedArm64NativeZlibVerified:true,nativeArm64RuntimeVerified:false,arbitraryDeflateStreamsVerified:false,gzipOrRawDeflateVerified:false,zlibPerformanceVerified:false,translationPerformanceVerified:false,gameCompressedAssetsTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppZlibArchiveNegatives(r,prior){
  let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x));const at=(x,path)=>path.reduce((v,k)=>v[k],x);
  const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyArmAppZlibArchive(copy,prior)}catch(e){err=e}if(!err?.message.startsWith("ARM APP ZLIB: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
  const walk=(v,path)=>{
    if(v===null||typeof v!=="object")return;
    if(Array.isArray(v)){
      trial(path,a=>a.push(null));
      for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}
    }else{
      trial(path,a=>a.unexpectedRawField=1);
      for(const k of Object.keys(v))trial(path,a=>delete a[k]);
    }
    for(const [k,x] of Object.entries(v)){
      if(x!==null&&typeof x==="object")walk(x,[...path,k]);
      else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});
    }
  };walk(r,[]);
  return rejected;
}

const armAppZlibRecord=JSON.parse(readFileSync(new URL("./evidence/47630720936.json",import.meta.url),"utf8"));
const armAppZlibArchive=verifyArmAppZlibArchive(armAppZlibRecord,armAppHeapRecord);
const armAppZlibNegatives=checkArmAppZlibArchiveNegatives(armAppZlibRecord,armAppHeapRecord);
// Batch 65: native HardwareBuffer logical CPU layout and reference accounting.
function verifyArmAppAhbArchive(r,prior){
 const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP AHB: "+msg)};
 const equal=(x,y,p)=>{
  if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
  assert(Array.isArray(x)===Array.isArray(y),p);
  const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();
  assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
  for(const k of yk)equal(x[k],y[k],p+"."+k);
 };
 const fields=(ks,v)=>Object.fromEntries(ks.split(" ").map(k=>[k,v]));
 const sourceRevision="0f5f9187b7a29da4a70acb24f9b9bdb26e9da842",run=47631511257;
 assert(prior.run===47630720936&&prior.aggregate.guestIdentity.abi==="x86_64"&&prior.aggregate.packageIdentity.elfMachine===183,"translated environment reference");
 const envKeys=["libpulseRepair","emulatorProvisionExitCode","runtimeDiagnostic","emulatorVersion","accelerationUsable","publicSdkInventory","ndkInventory","guestIdentity","translationAdmission","installExitCode","installSuccessMarker","packageAbiQueryExitCode"];
 const env=JSON.parse(JSON.stringify(Object.fromEntries(envKeys.map(k=>[k,prior.aggregate[k]]))));
 const trace=Array.from({length:21},(_,i)=>i+1),width=17,height=9,bytes=width*height*4;
 const hash=g=>{let h=2166136261;for(let y=0;y<height;y++)for(let x=0;x<width;x++)for(let k=0;k<4;k++)h=Math.imul(h^((g*53+y*19+x*11+k*67)&255),16777619)>>>0;return h};
 const native={machine:183,pointerBytes:8,uidMatches:1,pidMatches:1,tidMatches:1,supported:1,allocated:1,width,height,layers:1,rgbaFormatVerified:1,cpuUsageVerified:1,descriptionsVerified:2,strideBoundsVerified:2,retainedDescriptionMatches:1,extraReferenceAcquired:1,originalReferenceReleased:1,retainedReferenceReleased:1,planeWriteLocks:2,singlePlaneLayouts:2,pixelStrideMatches:2,rowStrideMatches:2,directReadLocks:2,unlocks:4,generation1BytesWritten:bytes,generation1Matches:bytes,generation1Hash:hash(1),generation2BytesWritten:bytes,generation2Matches:bytes,generation2Hash:hash(2),totalLogicalBytesWritten:2*bytes,totalLogicalByteComparisons:2*bytes,callerRetained:1,eventCount:21};
 const expected={run,job:146024902097,sourceRevision,aggregate:{schema:1,evidenceKind:"owned_single_x86_64_app_translated_arm64_native_ahb",run:String(run),sourceRevision,
 ...fields("gameApkBuilt gameApkInstalled privateAssetsUsed externalProbeTargets sharedGameplayVerified physicalPhonePairVerified nativeArm64Verified vulkanPresentationVerified physicalDisplayVerified screenshotsRetained gpuImportVerified fenceFdTransferVerified crossProcessBufferVerified javaHardwareBufferInteropVerified paddingBytesVerified bufferPerformanceVerified gameHardwareBufferPathTested rawBufferAddressesRetained rawPixelBytesRetained nativeArmGuestBootVerified translationPerformanceVerified rawProcessIdsRetained",false),
 ...fields("syntheticApkBuilt syntheticApkInstalled nativeAhbCpuAllocationVerified nativeAhbPlaneLayoutVerified nativeAhbRetainedReferenceVerified nativeAhbLogicalReadbackVerified appResultObserved probeCompleted translationAdvertisementVerified arm64InstallAttempted installedArm64AbiSelected translatedArm64NativeAhbVerified",true),
 ...env,packageIdentity:{elfMachine:183,elfClassBits:64,elfType:3,nativeLibraryEntries:1,androidDependencyVerified:true,librarySha256:"2ef8315535dad7bbd1b8e9705dba73fb7a61eea88067776ef67ef9816c28cb3b",apkSha256:"6e814f4793590ade93639e9e2b605188ab8f563f2ab06dd7a02567d15609ddac"},
 application:{outcome:"pass",identityVerified:true,libraryLoaded:true,javaCallerRetained:true,native,trace},instrumentationResultCode:-1,outcome:"arm64_app_native_ahb_cpu_plane_layout_retained_reference_readback_via_translation_verified"},
 oracleSelfTest:{negativeControlsRejected:130,...fields("oracleSelfTestPassed arm64MachineAndCallerTidRequired x86GuestAndBridgeAdvertisementRequired arm64PackageSelectionRequired supportedRgbaCpuAllocationRequired planeAndDescriptionStrideRequired retainedReferenceReadbackRequired exactLogicalBytesAndBalancedUnlocksRequired enumNamespaceCollisionRejected partialNotPromoted",true)},
 inventorySelfTest:{...fields("inventoryOraclePassed noBundledRetry incompletePackageRejected missingPackageFailureStops initialDataLayoutOraclePassed missingOrAmbiguousDataRejected",true),rawSdkOutputRetained:false}};
 equal(r,expected,"record");
 const a=r.aggregate,app=a.application,v=app.native,p=a.packageIdentity;
 let refs=0,locked=false,writes=0,reads=0,unlocks=0,descriptions=0;
 for(const e of app.trace){
  if(e===3){assert(refs===0,"allocate");refs++}
  if(e===8){assert(refs===1&&!locked,"acquire after unlock");refs++}
  if(e===9||e===20){assert(refs>0&&!locked,"release unlocked");refs--}
  if(e===4||e===10){assert(refs===1&&!locked,"describe live");descriptions++}
  if([5,11,14,17].includes(e)){assert(refs===1&&!locked,"serial lock");locked=true;if(e===5||e===14)writes++;else reads++}
  if([7,13,16,19].includes(e)){assert(refs===1&&locked,"balanced unlock");locked=false;unlocks++}
 }
 assert(refs===0&&!locked&&v.machine===p.elfMachine&&v.pointerBytes*8===p.elfClassBits&&v.uidMatches===1&&v.pidMatches===1&&v.tidMatches===1&&v.callerRetained===1&&app.javaCallerRetained&&p.androidDependencyVerified&&descriptions===v.descriptionsVerified&&v.strideBoundsVerified===descriptions&&writes===v.planeWriteLocks&&reads===v.directReadLocks&&unlocks===v.unlocks&&writes+reads===unlocks&&v.singlePlaneLayouts===writes&&v.pixelStrideMatches===writes&&v.rowStrideMatches===writes&&v.width*v.height*v.layers*4===bytes&&v.totalLogicalBytesWritten===v.generation1BytesWritten+v.generation2BytesWritten&&v.totalLogicalByteComparisons===v.generation1Matches+v.generation2Matches&&v.generation1Hash!==v.generation2Hash&&v.allocated+v.extraReferenceAcquired===v.originalReferenceReleased+v.retainedReferenceReleased&&app.trace.length===v.eventCount,"reference and logical layout accounting");
 return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,uidPidTidMatches:true,androidDependencyVerified:true,width,height,layers:1,descriptions,planeWriteLocks:writes,directReadLocks:reads,unlocks,referencesReleased:2,logicalBytesWritten:v.totalLogicalBytesWritten,logicalByteComparisons:v.totalLogicalByteComparisons,checksums:[v.generation1Hash,v.generation2Hash],javaCallerRetained:true,observedEvents:v.eventCount,translatedArm64NativeAhbVerified:true,nativeArm64RuntimeVerified:false,gpuImportVerified:false,fenceFdTransferVerified:false,crossProcessBufferVerified:false,javaHardwareBufferInteropVerified:false,paddingBytesVerified:false,bufferPerformanceVerified:false,translationPerformanceVerified:false,gameHardwareBufferPathTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppAhbArchiveNegatives(r,prior){
 let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x));const at=(x,path)=>path.reduce((v,k)=>v[k],x);
 const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyArmAppAhbArchive(copy,prior)}catch(e){err=e}if(!err?.message.startsWith("ARM APP AHB: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
 const walk=(v,path)=>{
  if(v===null||typeof v!=="object")return;
  if(Array.isArray(v)){trial(path,a=>a.push(null));for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}}
  else{trial(path,a=>a.unexpectedRawField=1);for(const k of Object.keys(v))trial(path,a=>delete a[k]);}
  for(const [k,x] of Object.entries(v)){if(x!==null&&typeof x==="object")walk(x,[...path,k]);else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});}
 };walk(r,[]);return rejected;
}

const armAppAhbRecord=JSON.parse(readFileSync(new URL("./evidence/47631511257.json",import.meta.url),"utf8"));
const armAppAhbArchive=verifyArmAppAhbArchive(armAppAhbRecord,armAppZlibRecord);
const armAppAhbNegatives=checkArmAppAhbArchiveNegatives(armAppAhbRecord,armAppZlibRecord);
// Batch 66: native offscreen EGL/GLES partial texture update and retirement.
function verifyArmAppEglArchive(r,prior){
 const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP EGL: "+msg)};
 const equal=(x,y,p)=>{
  if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
  assert(Array.isArray(x)===Array.isArray(y),p);
  const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
  for(const k of yk)equal(x[k],y[k],p+"."+k);
 };
 const fields=(ks,v)=>Object.fromEntries(ks.split(" ").map(k=>[k,v]));
 const sourceRevision="dd81d6a7880e675a70902ac030e55ffecce59e18",run=47632436579;
 assert(prior.run===47631511257&&prior.aggregate.guestIdentity.abi==="x86_64"&&prior.aggregate.packageIdentity.elfMachine===183,"translated environment reference");
 const envKeys=["libpulseRepair","emulatorProvisionExitCode","runtimeDiagnostic","emulatorVersion","accelerationUsable","publicSdkInventory","ndkInventory","guestIdentity","translationAdmission","installExitCode","installSuccessMarker","packageAbiQueryExitCode"];
 const env=JSON.parse(JSON.stringify(Object.fromEntries(envKeys.map(k=>[k,prior.aggregate[k]]))));
 const pixel=(g,x,y,k)=>k===3?255:255*((g+(k===0?x:k===1?y:x+y))&1);
 const patched=(x,y)=>x>=2&&x<6&&y>=1&&y<4;
 const hash=patch=>{let h=2166136261;for(let y=0;y<8;y++)for(let x=0;x<8;x++)for(let k=0;k<4;k++)h=Math.imul(h^pixel(patch&&patched(x,y)?2:1,x,y,k),16777619)>>>0;return h};
 const trace=Array.from({length:23},(_,i)=>i+1),pixels=8*8,patchPixels=4*3,bytes=pixels*4;
 const native={machine:183,pointerBytes:8,uidMatches:1,pidMatches:1,tidMatches:1,displayInitialized:1,apiBound:1,rgbaPbufferConfigVerified:1,pbufferCreated:1,pbufferDimensionsVerified:1,contextCreated:1,clientVersionAdmitted:1,currentBindingVerified:1,compiledShaders:2,linkedProgram:1,textureObjects:2,distinctTextures:1,initialUploadBytes:bytes,framebufferComplete:1,vertexBufferCreated:1,drawCalls:2,readbacks:2,generation1Matches:bytes,generation1Hash:hash(false),patchUploadBytes:patchPixels*4,generation2Matches:bytes,generation2Hash:hash(true),patchPixelsMatched:patchPixels,outsidePixelsMatched:pixels-patchPixels,changedPatchRgbBytes:patchPixels*3,unchangedOutsideBytes:(pixels-patchPixels)*4,totalByteComparisons:bytes*2,glObjectsDeleted:7,glErrorsAbsent:1,bindingReleased:1,contextDestroyed:1,surfaceDestroyed:1,displayTerminated:1,callerRetained:1,eventCount:23};
 const expected={run,job:146027827517,sourceRevision,aggregate:{schema:1,evidenceKind:"owned_single_x86_64_app_translated_arm64_native_egl",run:String(run),sourceRevision,
 ...fields("gameApkBuilt gameApkInstalled privateAssetsUsed externalProbeTargets sharedGameplayVerified physicalPhonePairVerified nativeArm64Verified vulkanPresentationVerified physicalDisplayVerified screenshotsRetained nativeWindowPresentationVerified physicalGpuVerified crossContextSharingVerified glPerformanceVerified generalGlesCompatibilityVerified gameGlesPathTested rawGlNamesRetained rawPixelBytesRetained nativeArmGuestBootVerified translationPerformanceVerified rawProcessIdsRetained",false),
 ...fields("syntheticApkBuilt syntheticApkInstalled nativeEglPbufferContextVerified nativeGlesTextureSamplingVerified nativeGlesPartialUpdateVerified nativeEglGlRetirementVerified appResultObserved probeCompleted translationAdvertisementVerified arm64InstallAttempted installedArm64AbiSelected translatedArm64NativeEglVerified",true),
 ...env,packageIdentity:{elfMachine:183,elfClassBits:64,elfType:3,nativeLibraryEntries:1,eglGlesDependenciesVerified:true,librarySha256:"175a2c7316a9f4816efca5406ec10c80563bb0ee7bc49560190c2772c706b309",apkSha256:"956180189bea1e57baebb3b884d5c69308800b72e7da59431e9a79eeaed8125e"},
 application:{outcome:"pass",identityVerified:true,libraryLoaded:true,javaCallerRetained:true,native,trace},instrumentationResultCode:-1,outcome:"arm64_app_native_egl_gles_offscreen_texture_partial_update_retirement_via_translation_verified"},
 oracleSelfTest:{negativeControlsRejected:146,...fields("oracleSelfTestPassed arm64MachineAndCallerTidRequired x86GuestAndBridgeAdvertisementRequired arm64PackageSelectionRequired pbufferAndCurrentContextRequired shaderTextureFramebufferRequired exactPatchAndOutsideReadbacksRequired objectAndContextRetirementRequired enumNamespaceCollisionRejected partialNotPromoted",true)},
 inventorySelfTest:{...fields("inventoryOraclePassed noBundledRetry incompletePackageRejected missingPackageFailureStops initialDataLayoutOraclePassed missingOrAmbiguousDataRejected",true),rawSdkOutputRetained:false}};
 equal(r,expected,"record");
 const a=r.aggregate,app=a.application,v=app.native,p=a.packageIdentity;
 let display=false,surface=false,context=false,bound=false,objects=0,draws=0,reads=0,updated=false;
 for(const e of app.trace){
  if(e===2){assert(!display,"initial display");display=true}
  if(e===5){assert(display&&!surface,"surface");surface=true}
  if(e===6){assert(display&&!context,"context");context=true}
  if(e===7){assert(context&&surface&&!bound,"binding");bound=true}
  if(e>=8&&e<=12){assert(bound,"object creation current");objects+=({8:2,9:1,10:2,11:1,12:1})[e]}
  if(e===13||e===16){assert(bound&&objects===7&&draws===reads&&(e===13?!updated:updated),"draw sequence");draws++}
  if(e===14||e===17){assert(bound&&draws===reads+1,"read sequence");reads++}
  if(e===15){assert(bound&&draws===1&&reads===1&&!updated,"update after first read");updated=true}
  if(e===18){assert(bound&&reads===2&&objects===7,"retire objects");objects=0}
  if(e===19){assert(bound&&!objects,"unbind");bound=false}
  if(e===20){assert(context&&!bound,"destroy context");context=false}
  if(e===21){assert(surface&&!bound,"destroy surface");surface=false}
  if(e===22){assert(display&&!context&&!surface,"terminate");display=false}
 }
 assert(!display&&!surface&&!context&&!bound&&!objects&&updated&&v.machine===p.elfMachine&&v.pointerBytes*8===p.elfClassBits&&p.eglGlesDependenciesVerified&&v.uidMatches===1&&v.pidMatches===1&&v.tidMatches===1&&v.callerRetained===1&&app.javaCallerRetained&&v.drawCalls===draws&&v.readbacks===reads&&v.patchPixelsMatched+v.outsidePixelsMatched===pixels&&v.patchUploadBytes===v.patchPixelsMatched*4&&v.changedPatchRgbBytes===v.patchPixelsMatched*3&&v.unchangedOutsideBytes===v.outsidePixelsMatched*4&&v.generation1Matches+v.generation2Matches===v.totalByteComparisons&&v.generation1Hash!==v.generation2Hash&&v.compiledShaders+v.linkedProgram+v.textureObjects+v.framebufferComplete+v.vertexBufferCreated===v.glObjectsDeleted&&app.trace.length===v.eventCount,"pixel and object retirement accounting");
 return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,uidPidTidMatches:true,eglGlesDependenciesVerified:true,pbufferContextVerified:true,compiledShaders:v.compiledShaders,drawCalls:draws,readbacks:reads,patchPixels:v.patchPixelsMatched,outsidePixels:v.outsidePixelsMatched,changedPatchRgbBytes:v.changedPatchRgbBytes,unchangedOutsideBytes:v.unchangedOutsideBytes,byteComparisons:v.totalByteComparisons,checksums:[v.generation1Hash,v.generation2Hash],glObjectsDeleted:v.glObjectsDeleted,eglRetired:true,javaCallerRetained:true,observedEvents:v.eventCount,translatedArm64NativeEglVerified:true,nativeArm64RuntimeVerified:false,nativeWindowPresentationVerified:false,physicalGpuVerified:false,crossContextSharingVerified:false,glPerformanceVerified:false,generalGlesCompatibilityVerified:false,translationPerformanceVerified:false,gameGlesPathTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppEglArchiveNegatives(r,prior){
 let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x));const at=(x,path)=>path.reduce((v,k)=>v[k],x);
 const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyArmAppEglArchive(copy,prior)}catch(e){err=e}if(!err?.message.startsWith("ARM APP EGL: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
 const walk=(v,path)=>{
  if(v===null||typeof v!=="object")return;
  if(Array.isArray(v)){trial(path,a=>a.push(null));for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}}
  else{trial(path,a=>a.unexpectedRawField=1);for(const k of Object.keys(v))trial(path,a=>delete a[k]);}
  for(const [k,x] of Object.entries(v)){if(x!==null&&typeof x==="object")walk(x,[...path,k]);else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});}
 };walk(r,[]);return rejected;
}

const armAppEglRecord=JSON.parse(readFileSync(new URL("./evidence/47632436579.json",import.meta.url),"utf8"));
const armAppEglArchive=verifyArmAppEglArchive(armAppEglRecord,armAppAhbRecord);
const armAppEglNegatives=checkArmAppEglArchiveNegatives(armAppEglRecord,armAppAhbRecord);
// Batch 67: native HardwareBuffer EGLImage import, sampled epochs and retirement.
function verifyArmAppImageArchive(r,prior){
 const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP IMAGE: "+msg)};
 const equal=(x,y,p)=>{
  if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
  assert(Array.isArray(x)===Array.isArray(y),p);
  const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();
  assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
  for(const k of yk)equal(x[k],y[k],p+"."+k);
 };
 const fields=(ks,v)=>Object.fromEntries(ks.split(" ").map(k=>[k,v]));
 const sourceRevision="7c878c57721aeead76dfb1df7260e7457af256cd",run=47633354170;
 assert(prior.run===47632436579&&prior.aggregate.guestIdentity.abi==="x86_64"&&prior.aggregate.packageIdentity.elfMachine===183,"translated environment reference");
 const envKeys=["libpulseRepair","emulatorProvisionExitCode","runtimeDiagnostic","emulatorVersion","accelerationUsable","publicSdkInventory","ndkInventory","guestIdentity","translationAdmission","installExitCode","installSuccessMarker","packageAbiQueryExitCode"];
 const env=JSON.parse(JSON.stringify(Object.fromEntries(envKeys.map(k=>[k,prior.aggregate[k]]))));
 const pixel=(g,x,y,k)=>{const row=Math.min(y,7-y);return k===3?255:255*((g+(k===0?x:k===1?row:x+row))&1)};
 const pattern=g=>Array.from({length:256},(_,i)=>pixel(g,Math.floor(i/4)%8,Math.floor(i/32),i%4));
 const first=pattern(1),second=pattern(2),hash=bytes=>bytes.reduce((h,b)=>Math.imul(h^b,16777619)>>>0,2166136261);
 const changed=first.filter((b,i)=>i%4!==3&&b!==second[i]).length,alpha=first.filter((b,i)=>i%4===3&&b===second[i]).length;
 const bytes=8*8*4,trace=Array.from({length:40},(_,i)=>i+1);
 const native={machine:183,pointerBytes:8,uidMatches:1,pidMatches:1,tidMatches:1,displayInitialized:1,apiBound:1,rgbaPbufferConfigVerified:1,pbufferCreated:1,pbufferDimensionsVerified:1,contextCreated:1,clientVersionAdmitted:1,currentBindingVerified:1,requiredEglExtensions:3,requiredGlExtension:1,resolvedFunctions:4,gateFailure:0,supported:1,allocated:1,descriptionVerified:1,strideBounded:1,compiledShaders:2,linkedProgram:1,targetTextureCreated:1,framebufferComplete:1,vertexBufferCreated:1,cpuWriteLocks:2,cpuUnlocks:2,logicalBytesWritten:bytes*2,nativeClientBuffers:2,imagesCreated:2,importedTextures:2,drawCalls:2,readbacks:2,generation1Matches:bytes,generation1Hash:hash(first),generation2Matches:bytes,generation2Hash:hash(second),changedRgbBytes:changed,unchangedAlphaBytes:alpha,totalByteComparisons:bytes*2,importedTexturesDeleted:2,imagesDestroyed:2,hardwareBufferReleased:1,otherGlObjectsDeleted:6,glErrorsAbsent:1,bindingReleased:1,contextDestroyed:1,surfaceDestroyed:1,displayTerminated:1,callerRetained:1,eventCount:40};
 const expected={run,job:146030760564,sourceRevision,aggregate:{schema:1,evidenceKind:"owned_single_x86_64_app_translated_arm64_native_image",run:String(run),sourceRevision,
 ...fields("gameApkBuilt gameApkInstalled privateAssetsUsed externalProbeTargets sharedGameplayVerified physicalPhonePairVerified nativeArm64Verified vulkanPresentationVerified physicalDisplayVerified screenshotsRetained liveImageCpuRewriteVerified explicitFenceTransferVerified crossProcessBufferVerified physicalGpuVerified nativeWindowPresentationVerified imageImportPerformanceVerified gameImageImportPathTested rawImageHandlesRetained rawPixelBytesRetained nativeArmGuestBootVerified translationPerformanceVerified rawProcessIdsRetained",false),
 ...fields("syntheticApkBuilt syntheticApkInstalled nativeImageExtensionAdmissionVerified nativeAhbEglImageImportVerified nativeImageSampledEpochsVerified nativeImageEpochRetirementVerified appResultObserved probeCompleted translationAdvertisementVerified arm64InstallAttempted installedArm64AbiSelected translatedArm64NativeImageVerified",true),
 ...env,packageIdentity:{elfMachine:183,elfClassBits:64,elfType:3,nativeLibraryEntries:1,androidEglGlesDependenciesVerified:true,librarySha256:"37ee307703a694e8db8b85e069a23d04d6a9ec39562916e3109662e1fe692228",apkSha256:"2b998e22aa1f50fc2c06375e78439685aaca6edd46abad9cdf4f294a059e63af"},
 application:{outcome:"pass",identityVerified:true,libraryLoaded:true,javaCallerRetained:true,native,trace},instrumentationResultCode:-1,outcome:"arm64_app_native_image_ahb_import_sampled_epochs_retirement_via_translation_verified"},
 oracleSelfTest:{negativeControlsRejected:205,...fields("oracleSelfTestPassed arm64MachineAndCallerTidRequired x86GuestAndBridgeAdvertisementRequired arm64PackageSelectionRequired extensionAndFunctionAdmissionRequired cpuUnlockBeforeImageImportRequired twoExactSampledEpochsRequired textureImageRetirementBeforeRewriteRequired enumNamespaceCollisionRejected partialNotPromoted",true)},
 inventorySelfTest:{...fields("inventoryOraclePassed noBundledRetry incompletePackageRejected missingPackageFailureStops initialDataLayoutOraclePassed missingOrAmbiguousDataRejected",true),rawSdkOutputRetained:false}};
 equal(r,expected,"record");
 const a=r.aggregate,app=a.application,v=app.native,p=a.packageIdentity;
 let display=false,surface=false,context=false,bound=false,admitted=false,supported=false,buffer=false,objects=0,locked=false,client=false,image=false,texture=false,epoch=0,locks=0,unlocks=0,images=0,destroyed=0,textures=0,deleted=0,draws=0,reads=0;
 for(const e of app.trace){
  if(e===2){assert(!display,"display");display=true}
  if(e===5){assert(display&&!surface,"surface");surface=true}
  if(e===6){assert(display&&!context,"context");context=true}
  if(e===7){assert(context&&surface&&!bound,"binding");bound=true}
  if(e===8){assert(bound&&!admitted,"extension and function admission");admitted=true}
  if(e===9){assert(admitted&&!supported,"usage supported");supported=true}
  if(e===10){assert(supported&&!buffer,"owned buffer");buffer=true}
  if(e>=11&&e<=15){assert(bound&&buffer,"GL object creation");objects+=e===11?2:1}
  if(e>=16&&e<=33){
   const stage=(e-16)%9;
   if(stage===0){assert(bound&&buffer&&objects===6&&!locked&&!client&&!image&&!texture&&epoch===reads&&epoch===destroyed,"CPU lock after previous image retirement");locked=true;locks++}
   if(stage===1){assert(locked,"CPU unlock");locked=false;unlocks++}
   if(stage===2){assert(buffer&&!locked&&!client&&!image&&!texture&&unlocks===locks,"native client after unlock");client=true}
   if(stage===3){assert(client&&!image&&!locked,"EGLImage import");image=true;images++}
   if(stage===4){assert(image&&!texture,"texture sibling");texture=true;textures++}
   if(stage===5){assert(texture&&image&&draws===epoch,"draw");draws++}
   if(stage===6){assert(texture&&image&&draws===reads+1,"readback");reads++}
   if(stage===7){assert(texture&&image&&reads===epoch+1,"retire texture after readback");texture=false;deleted++}
   if(stage===8){assert(image&&!texture&&!locked&&client,"destroy image after texture");image=false;client=false;destroyed++;epoch++}
  }
  if(e===34){assert(buffer&&epoch===2&&!locked&&!client&&!image&&!texture,"release buffer after both images");buffer=false}
  if(e===35){assert(bound&&!buffer&&objects===6,"retire other GL objects");objects=0}
  if(e===36){assert(bound&&!objects,"unbind");bound=false}
  if(e===37){assert(context&&!bound,"destroy context");context=false}
  if(e===38){assert(surface&&!bound,"destroy surface");surface=false}
  if(e===39){assert(display&&!context&&!surface,"terminate");display=false}
 }
 assert(!display&&!surface&&!context&&!bound&&!buffer&&!objects&&!locked&&!client&&!image&&!texture&&epoch===2&&v.machine===p.elfMachine&&v.pointerBytes*8===p.elfClassBits&&p.androidEglGlesDependenciesVerified&&v.uidMatches===1&&v.pidMatches===1&&v.tidMatches===1&&v.callerRetained===1&&app.javaCallerRetained&&v.gateFailure===0&&v.cpuWriteLocks===locks&&v.cpuUnlocks===unlocks&&locks===unlocks&&v.nativeClientBuffers===images&&v.imagesCreated===images&&v.imagesDestroyed===destroyed&&images===destroyed&&v.importedTextures===textures&&v.importedTexturesDeleted===deleted&&textures===deleted&&v.drawCalls===draws&&v.readbacks===reads&&draws===reads&&reads===epoch&&v.logicalBytesWritten===bytes*locks&&v.generation1Matches+v.generation2Matches===v.totalByteComparisons&&v.totalByteComparisons===bytes*reads&&v.generation1Hash!==v.generation2Hash&&v.changedRgbBytes+v.unchangedAlphaBytes===bytes&&v.compiledShaders+v.linkedProgram+v.targetTextureCreated+v.framebufferComplete+v.vertexBufferCreated===v.otherGlObjectsDeleted&&app.trace.length===v.eventCount,"epoch and retirement accounting");
 return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,uidPidTidMatches:true,androidEglGlesDependenciesVerified:true,extensionAdmissionVerified:true,epochs:epoch,cpuLocks:locks,cpuUnlocks:unlocks,imagesCreated:images,imagesDestroyed:destroyed,importedTextures:textures,importedTexturesDeleted:deleted,drawCalls:draws,readbacks:reads,logicalBytesWritten:v.logicalBytesWritten,byteComparisons:v.totalByteComparisons,changedRgbBytes:v.changedRgbBytes,unchangedAlphaBytes:v.unchangedAlphaBytes,checksums:[v.generation1Hash,v.generation2Hash],hardwareBufferReleased:true,otherGlObjectsDeleted:v.otherGlObjectsDeleted,eglRetired:true,javaCallerRetained:true,observedEvents:v.eventCount,translatedArm64NativeImageVerified:true,nativeArm64RuntimeVerified:false,liveImageCpuRewriteVerified:false,explicitFenceTransferVerified:false,crossProcessBufferVerified:false,physicalGpuVerified:false,nativeWindowPresentationVerified:false,imageImportPerformanceVerified:false,translationPerformanceVerified:false,gameImageImportPathTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppImageArchiveNegatives(r,prior){
 let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x));const at=(x,path)=>path.reduce((v,k)=>v[k],x);
 const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyArmAppImageArchive(copy,prior)}catch(e){err=e}if(!err?.message.startsWith("ARM APP IMAGE: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
 const walk=(v,path)=>{
  if(v===null||typeof v!=="object")return;
  if(Array.isArray(v)){trial(path,a=>a.push(null));for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}}
  else{trial(path,a=>a.unexpectedRawField=1);for(const k of Object.keys(v))trial(path,a=>delete a[k]);}
  for(const [k,x] of Object.entries(v)){if(x!==null&&typeof x==="object")walk(x,[...path,k]);else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});}
 };walk(r,[]);return rejected;
}

const armAppImageRecord=JSON.parse(readFileSync(new URL("./evidence/47633354170.json",import.meta.url),"utf8"));
const armAppImageArchive=verifyArmAppImageArchive(armAppImageRecord,armAppEglRecord);
const armAppImageNegatives=checkArmAppImageArchiveNegatives(armAppImageRecord,armAppEglRecord);
// Batch 68: native ES3 pixel-pack offsets, fences and read-map epochs.
function verifyArmAppPackArchive(r,prior){
 const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP PACK: "+msg)};
 const equal=(x,y,p)=>{
  if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
  assert(Array.isArray(x)===Array.isArray(y),p);
  const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
  for(const k of yk)equal(x[k],y[k],p+"."+k);
 };
 const fields=(ks,v)=>Object.fromEntries(ks.split(" ").map(k=>[k,v]));
 const sourceRevision="926d93ecbcc25863d460a6de0874761723a2bd5a",run=47635877400;
 assert(prior.run===47633354170&&prior.aggregate.guestIdentity.abi==="x86_64"&&prior.aggregate.packageIdentity.elfMachine===183,"translated environment reference");
 const envKeys=["libpulseRepair","emulatorProvisionExitCode","runtimeDiagnostic","emulatorVersion","accelerationUsable","publicSdkInventory","ndkInventory","guestIdentity","translationAdmission","installExitCode","installSuccessMarker","packageAbiQueryExitCode"];
 const env=JSON.parse(JSON.stringify(Object.fromEntries(envKeys.map(k=>[k,prior.aggregate[k]]))));
 const side=8,bytes=side*side*4,packBytes=576,offsets=[16,304],guard=packBytes-2*bytes;
 assert(offsets[0]>0&&offsets[0]+bytes<offsets[1]&&offsets[1]+bytes<packBytes&&guard===64,"disjoint bounded slots");
 const pixels=g=>Array.from({length:bytes},(_,i)=>{
  const x=Math.floor(i/4)%side,y=Math.floor(i/(4*side)),patch=x>=2&&x<5&&y>=1&&y<5;
  return (g===1?(patch?[0,255,0,255]:[255,0,0,255]):(patch?[255,255,255,255]:[0,0,255,255]))[i%4];
 });
 const hash=p=>p.reduce((h,b)=>Math.imul(h^b,16777619)>>>0,2166136261);
 const first=pixels(1),second=pixels(2),trace=Array.from({length:33},(_,i)=>i+1);
 const native={machine:183,pointerBytes:8,uidMatches:1,pidMatches:1,tidMatches:1,displayInitialized:1,apiBound:1,rgbaPbufferConfigVerified:1,pbufferCreated:1,pbufferDimensionsVerified:1,contextCreated:1,clientVersionAdmitted:1,currentBindingVerified:1,glMajorAdmitted:1,targetTextureCreated:1,framebufferComplete:1,packBufferCreated:1,packBufferBytes:packBytes,packStateVerified:1,clearEpochs:2,offsetReadbacks:2,fencesCreated:2,fencesSignaled:2,readMaps:2,fullBufferComparisons:packBytes*2,guardByteComparisons:guard*2,untouchedSecondSlotComparisons:bytes,retainedFirstSlotComparisons:bytes,generation1Matches:bytes,generation1Hash:hash(first),generation2Matches:bytes,generation2Hash:hash(second),unmaps:2,fencesDeleted:2,glObjectsDeleted:3,glErrorsAbsent:1,bindingReleased:1,contextDestroyed:1,surfaceDestroyed:1,displayTerminated:1,callerRetained:1,eventCount:33};
 const expected={run,job:146038819652,sourceRevision,aggregate:{schema:1,evidenceKind:"owned_single_x86_64_app_translated_arm64_native_pack",run:String(run),sourceRevision,
 ...fields("gameApkBuilt gameApkInstalled privateAssetsUsed externalProbeTargets sharedGameplayVerified physicalPhonePairVerified nativeArm64Verified vulkanPresentationVerified physicalDisplayVerified screenshotsRetained nativeWindowPresentationVerified physicalGpuVerified crossContextSharingVerified asynchronousPerformanceVerified persistentMappingVerified hardwareBufferImportVerified packPerformanceVerified generalEs3CompatibilityVerified gamePackPathTested rawGlNamesRetained rawPixelBytesRetained nativeArmGuestBootVerified translationPerformanceVerified rawProcessIdsRetained",false),
 ...fields("syntheticApkBuilt syntheticApkInstalled nativeEs3PbufferContextVerified nativePixelPackOffsetsVerified nativePixelPackFenceMapEpochsVerified nativePackRetirementVerified appResultObserved probeCompleted translationAdvertisementVerified arm64InstallAttempted installedArm64AbiSelected translatedArm64NativePackVerified",true),
 ...env,packageIdentity:{elfMachine:183,elfClassBits:64,elfType:3,nativeLibraryEntries:1,eglGles3DependenciesVerified:true,librarySha256:"550de7dab635118f0b1dd45cfbc02eef2f45339f8658e78d5c8af21f8bb5135b",apkSha256:"9ff88aada0f30dd1d3af3e99e3644c4fafe0ca7eecbe5a435041a6947ce1d725"},
 application:{outcome:"pass",identityVerified:true,libraryLoaded:true,javaCallerRetained:true,native,trace},instrumentationResultCode:-1,outcome:"arm64_app_native_pack_disjoint_offsets_fence_map_retirement_via_translation_verified"},
 oracleSelfTest:{negativeControlsRejected:170,...fields("oracleSelfTestPassed arm64MachineAndCallerTidRequired x86GuestAndBridgeAdvertisementRequired arm64PackageSelectionRequired pbufferAndCurrentContextRequired es3FramebufferPackStateRequired exactBothSlotsAndGuardBytesRequired fenceMapAndObjectRetirementRequired enumNamespaceCollisionRejected partialNotPromoted",true)},
 inventorySelfTest:{...fields("inventoryOraclePassed noBundledRetry incompletePackageRejected missingPackageFailureStops initialDataLayoutOraclePassed missingOrAmbiguousDataRejected",true),rawSdkOutputRetained:false}};
 equal(r,expected,"record");
 const a=r.aggregate,app=a.application,v=app.native,p=a.packageIdentity;
 let display=false,surface=false,context=false,bound=false,es3=false,objects=0,packState=false,mapped=false,fence=false,signaled=false,clears=0,reads=0,created=0,waits=0,maps=0,compared=0,unmaps=0,deleted=0;
 for(const e of app.trace){
  if(e===2){assert(!display,"display");display=true}
  if(e===5){assert(display&&!surface,"surface");surface=true}
  if(e===6){assert(display&&!context,"context");context=true}
  if(e===7){assert(context&&surface&&!bound,"current binding");bound=true}
  if(e===8){assert(bound&&!es3,"ES3 admission");es3=true}
  if(e>=9&&e<=11){assert(es3&&bound,"owned GL object");objects++}
  if(e===12){assert(objects===3,"pack state");packState=true}
  if(e>=13&&e<=28){
   const stage=(e-13)%8;
   if(stage===0){assert(bound&&packState&&!mapped&&!fence&&!signaled&&clears===deleted,"fresh clear after retirement");clears++}
   if(stage===1){assert(clears===reads+1&&!mapped&&!fence,"offset readback");reads++}
   if(stage===2){assert(reads===created+1&&!fence&&!mapped,"fence after readback");fence=true;created++}
   if(stage===3){assert(fence&&!signaled&&!mapped,"wait before map");signaled=true;waits++}
   if(stage===4){assert(fence&&signaled&&!mapped,"read map after signal");mapped=true;maps++}
   if(stage===5){assert(mapped&&signaled&&compared+1===maps,"mapped full buffer compare");compared++}
   if(stage===6){assert(mapped&&compared===maps,"unmap after compare");mapped=false;unmaps++}
   if(stage===7){assert(fence&&signaled&&!mapped&&unmaps===created,"delete fence after unmap");fence=false;signaled=false;deleted++}
  }
  if(e===29){assert(bound&&!mapped&&!fence&&deleted===2&&objects===3,"retire GL objects");objects=0;packState=false}
  if(e===30){assert(bound&&!objects,"unbind");bound=false}
  if(e===31){assert(context&&!bound,"destroy context");context=false}
  if(e===32){assert(surface&&!bound,"destroy surface");surface=false}
  if(e===33){assert(display&&!context&&!surface&&!bound,"terminate display and caller check");display=false}
 }
 assert(!display&&!surface&&!context&&!bound&&!objects&&!mapped&&!fence&&!signaled&&!packState&&clears===2&&clears===reads&&reads===created&&created===waits&&waits===maps&&maps===compared&&compared===unmaps&&unmaps===deleted&&v.clearEpochs===clears&&v.offsetReadbacks===reads&&v.fencesCreated===created&&v.fencesSignaled===waits&&v.readMaps===maps&&v.unmaps===unmaps&&v.fencesDeleted===deleted&&v.fullBufferComparisons===packBytes*compared&&v.guardByteComparisons===guard*compared&&v.generation1Matches+v.generation2Matches+v.untouchedSecondSlotComparisons+v.retainedFirstSlotComparisons+v.guardByteComparisons===v.fullBufferComparisons&&v.generation1Hash!==v.generation2Hash&&v.targetTextureCreated+v.framebufferComplete+v.packBufferCreated===v.glObjectsDeleted&&v.machine===p.elfMachine&&v.pointerBytes*8===p.elfClassBits&&p.eglGles3DependenciesVerified&&v.uidMatches===1&&v.pidMatches===1&&v.tidMatches===1&&v.callerRetained===1&&app.javaCallerRetained&&app.trace.length===v.eventCount,"pack epochs, bytes and retirement accounting");
 return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,uidPidTidMatches:true,eglGles3DependenciesVerified:true,es3ContextVerified:true,packBufferBytes:packBytes,clearEpochs:clears,offsetReadbacks:reads,fencesCreated:created,fencesSignaled:waits,readMaps:maps,unmaps,fencesDeleted:deleted,fullBufferComparisons:v.fullBufferComparisons,guardByteComparisons:v.guardByteComparisons,untouchedSecondSlotComparisons:v.untouchedSecondSlotComparisons,retainedFirstSlotComparisons:v.retainedFirstSlotComparisons,checksums:[v.generation1Hash,v.generation2Hash],glObjectsDeleted:v.glObjectsDeleted,eglRetired:true,javaCallerRetained:true,observedEvents:v.eventCount,translatedArm64NativePackVerified:true,nativeArm64RuntimeVerified:false,asynchronousPerformanceVerified:false,persistentMappingVerified:false,hardwareBufferImportVerified:false,physicalGpuVerified:false,nativeWindowPresentationVerified:false,packPerformanceVerified:false,translationPerformanceVerified:false,gamePackPathTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppPackArchiveNegatives(r,prior){
 let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x));const at=(x,path)=>path.reduce((v,k)=>v[k],x);
 const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyArmAppPackArchive(copy,prior)}catch(e){err=e}if(!err?.message.startsWith("ARM APP PACK: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
 const walk=(v,path)=>{
  if(v===null||typeof v!=="object")return;
  if(Array.isArray(v)){trial(path,a=>a.push(null));for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}}
  else{trial(path,a=>a.unexpectedRawField=1);for(const k of Object.keys(v))trial(path,a=>delete a[k]);}
  for(const [k,x] of Object.entries(v)){if(x!==null&&typeof x==="object")walk(x,[...path,k]);else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});}
 };walk(r,[]);return rejected;
}

const armAppPackRecord=JSON.parse(readFileSync(new URL("./evidence/47635877400.json",import.meta.url),"utf8"));
const armAppPackArchive=verifyArmAppPackArchive(armAppPackRecord,armAppImageRecord);
const armAppPackNegatives=checkArmAppPackArchiveNegatives(armAppPackRecord,armAppImageRecord);
// Batch 69: native ES3 VAO capture and indexed A/B/A draws.
function verifyArmAppVaoArchive(r,prior){
 const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP VAO: "+msg)};
 const equal=(x,y,p)=>{
  if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
  assert(Array.isArray(x)===Array.isArray(y),p);
  const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
  for(const k of yk)equal(x[k],y[k],p+"."+k);
 };
 const fields=(ks,v)=>Object.fromEntries(ks.split(" ").map(k=>[k,v]));
 const sourceRevision="eb312e5df3095ba5501bba4533a0fe96eac28c6c",run=47637689895;
 assert(prior.run===47635877400&&prior.aggregate.guestIdentity.abi==="x86_64"&&prior.aggregate.packageIdentity.elfMachine===183,"translated environment reference");
 const envKeys=["libpulseRepair","emulatorProvisionExitCode","runtimeDiagnostic","emulatorVersion","accelerationUsable","publicSdkInventory","ndkInventory","guestIdentity","translationAdmission","installExitCode","installSuccessMarker","packageAbiQueryExitCode"];
 const env=JSON.parse(JSON.stringify(Object.fromEntries(envKeys.map(k=>[k,prior.aggregate[k]]))));
 env.publicSdkInventory.availableGiBAtStart=87;
 const side=8,bytes=side*side*4,vertexBytes=2*8*6*4,indexBytes=2*8*2,indexOffset=2*2,indexCount=6;
 assert(indexOffset>0&&indexOffset+indexCount*2===indexBytes/2,"bounded EBO offset");
 const pixels=b=>Array.from({length:bytes},(_,i)=>{
  const x=Math.floor(i/4)%side,k=i%4,foreground=b?x>=side/2:x<side/2;
  return k===3||(foreground&&k===(b?2:0))?255:0;
 });
 const hash=p=>p.reduce((h,b)=>Math.imul(h^b,16777619)>>>0,2166136261);
 const first=pixels(false),second=pixels(true),returned=pixels(false),trace=Array.from({length:30},(_,i)=>i+1);
 const native={machine:183,pointerBytes:8,uidMatches:1,pidMatches:1,tidMatches:1,displayInitialized:1,apiBound:1,rgbaPbufferConfigVerified:1,pbufferCreated:1,pbufferDimensionsVerified:1,contextCreated:1,clientVersionAdmitted:1,currentBindingVerified:1,glMajorAdmitted:1,compiledShaders:2,linkedProgram:1,targetTextureCreated:1,framebufferComplete:1,vertexArraysCreated:2,vertexBuffersCreated:2,indexBuffersCreated:2,initialEmptyVaosVerified:2,vertexBytesUploaded:vertexBytes,indexBytesUploaded:indexBytes,attributeSetups:4,indexBufferSetups:2,defaultVaoEmptyVerified:1,capturedBindingChecks:3,attributeCaptureChecks:6,globalArrayBufferDistractions:3,indexedDraws:3,readbacks:3,firstMatches:bytes,firstHash:hash(first),secondMatches:bytes,secondHash:hash(second),returnMatches:bytes,returnHash:hash(returned),returnBytesIdentical:first.filter((v,i)=>v===returned[i]).length,totalByteComparisons:bytes*3,foregroundPixelsMatched:side*side/2*3,backgroundPixelsMatched:side*side/2*3,glObjectsDeleted:11,glErrorsAbsent:1,bindingReleased:1,contextDestroyed:1,surfaceDestroyed:1,displayTerminated:1,callerRetained:1,eventCount:30};
 const expected={run,job:146044565683,sourceRevision,aggregate:{schema:1,evidenceKind:"owned_single_x86_64_app_translated_arm64_native_vao",run:String(run),sourceRevision,
 ...fields("gameApkBuilt gameApkInstalled privateAssetsUsed externalProbeTargets sharedGameplayVerified physicalPhonePairVerified nativeArm64Verified vulkanPresentationVerified physicalDisplayVerified screenshotsRetained nativeWindowPresentationVerified physicalGpuVerified crossContextSharingVerified arbitraryVertexFormatsVerified arbitraryIndexFormatsVerified instancedRenderingVerified vaoPerformanceVerified generalEs3CompatibilityVerified gameVaoPathTested rawGlNamesRetained rawPixelBytesRetained nativeArmGuestBootVerified translationPerformanceVerified rawProcessIdsRetained",false),
 ...fields("syntheticApkBuilt syntheticApkInstalled nativeEs3PbufferContextVerified nativeVaoCaptureVerified nativeIndexedABARenderVerified nativeVaoRetirementVerified appResultObserved probeCompleted translationAdvertisementVerified arm64InstallAttempted installedArm64AbiSelected translatedArm64NativeVaoVerified",true),
 ...env,packageIdentity:{elfMachine:183,elfClassBits:64,elfType:3,nativeLibraryEntries:1,eglGles3DependenciesVerified:true,librarySha256:"4a035cd723d9f4cadbd4f4e08ec9a67ebdad0b950fcfa908b7cf541ee5156964",apkSha256:"1f0ec5d3e9cdb791abd445ae87bee6ecee3c0f58f8e1512bdd67b9dc4fe0ce51"},
 application:{outcome:"pass",identityVerified:true,libraryLoaded:true,javaCallerRetained:true,native,trace},instrumentationResultCode:-1,outcome:"arm64_app_native_vao_captured_bindings_indexed_aba_retirement_via_translation_verified"},
 oracleSelfTest:{negativeControlsRejected:180,...fields("oracleSelfTestPassed arm64MachineAndCallerTidRequired x86GuestAndBridgeAdvertisementRequired arm64PackageSelectionRequired pbufferAndCurrentContextRequired es3FramebufferAndProgramRequired capturedBindingsAndExactABAReadbacksRequired vaoBufferAndContextRetirementRequired enumNamespaceCollisionRejected partialNotPromoted",true)},
 inventorySelfTest:{...fields("inventoryOraclePassed noBundledRetry incompletePackageRejected missingPackageFailureStops initialDataLayoutOraclePassed missingOrAmbiguousDataRejected",true),rawSdkOutputRetained:false}};
 equal(r,expected,"record");
 const a=r.aggregate,app=a.application,v=app.native,p=a.packageIdentity;
 let display=false,surface=false,context=false,bound=false,es3=false,objects=0,setup=0,defaultVao=false,captures=0,draws=0,reads=0;
 const captureOrder=[],drawOrder=[],readOrder=[];
 for(const e of app.trace){
  if(e===2){assert(!display,"display");display=true}
  if(e===5){assert(display&&!surface,"surface");surface=true}
  if(e===6){assert(display&&!context,"context");context=true}
  if(e===7){assert(context&&surface&&!bound,"current binding");bound=true}
  if(e===8){assert(bound&&!es3,"ES3 admission");es3=true}
  if(e>=9&&e<=12){assert(es3&&bound,"owned GL object");objects+=e===9?2:1}
  if(e===13||e===14){assert(objects===5+3*setup&&captures===0&&draws===0&&reads===0,"configure distinct VAOs before drawing");setup++;objects+=3}
  if(e===15){assert(setup===2&&objects===11,"default VAO isolated");defaultVao=true}
  if(e>=16&&e<=24){
   const epoch=Math.floor((e-16)/3),stage=(e-16)%3,slot=epoch===1?"B":"A";
   if(stage===0){assert(bound&&defaultVao&&setup===2&&captures===epoch&&draws===epoch&&reads===epoch,"capture without reconfiguration");captureOrder.push(slot);captures++}
   if(stage===1){assert(captures===draws+1&&reads===draws,"indexed draw after capture");drawOrder.push(slot);draws++}
   if(stage===2){assert(draws===reads+1&&captures===draws,"exact readback after draw");readOrder.push(slot);reads++}
  }
  if(e===25){assert(bound&&reads===3&&objects===11,"retire GL objects");objects=0}
  if(e===26){assert(bound&&!objects,"unbind");bound=false}
  if(e===27){assert(context&&!bound,"destroy context");context=false}
  if(e===28){assert(surface&&!bound,"destroy surface");surface=false}
  if(e===29){assert(display&&!context&&!surface&&!bound,"terminate display");display=false}
  if(e===30){assert(!display&&!bound&&!objects,"caller retained after retirement")}
 }
 assert(!display&&!surface&&!context&&!bound&&!objects&&setup===2&&captures===3&&draws===captures&&reads===draws&&captureOrder.join("")==="ABA"&&drawOrder.join("")==="ABA"&&readOrder.join("")==="ABA"&&v.vertexArraysCreated===setup&&v.vertexBuffersCreated===setup&&v.indexBuffersCreated===setup&&v.initialEmptyVaosVerified===setup&&v.attributeSetups===setup*2&&v.indexBufferSetups===setup&&v.capturedBindingChecks===captures&&v.attributeCaptureChecks===captures*2&&v.globalArrayBufferDistractions===captures&&v.indexedDraws===draws&&v.readbacks===reads&&v.vertexBytesUploaded===vertexBytes&&v.indexBytesUploaded===indexBytes&&v.firstMatches+v.secondMatches+v.returnMatches===v.totalByteComparisons&&v.totalByteComparisons===reads*bytes&&4*(v.foregroundPixelsMatched+v.backgroundPixelsMatched)===v.totalByteComparisons&&v.firstHash===v.returnHash&&v.firstHash!==v.secondHash&&v.returnBytesIdentical===bytes&&v.compiledShaders+v.linkedProgram+v.targetTextureCreated+v.framebufferComplete+v.vertexArraysCreated+v.vertexBuffersCreated+v.indexBuffersCreated===v.glObjectsDeleted&&v.machine===p.elfMachine&&v.pointerBytes*8===p.elfClassBits&&p.eglGles3DependenciesVerified&&v.uidMatches===1&&v.pidMatches===1&&v.tidMatches===1&&v.callerRetained===1&&app.javaCallerRetained&&app.trace.length===v.eventCount,"VAO capture, ABA bytes and retirement accounting");
 return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,uidPidTidMatches:true,eglGles3DependenciesVerified:true,es3ContextVerified:true,vertexArrays:setup,vertexBuffers:v.vertexBuffersCreated,indexBuffers:v.indexBuffersCreated,vertexBytesUploaded:v.vertexBytesUploaded,indexBytesUploaded:v.indexBytesUploaded,capturedBindingChecks:captures,attributeCaptureChecks:v.attributeCaptureChecks,globalArrayBufferDistractions:v.globalArrayBufferDistractions,indexedDraws:draws,readbacks:reads,captureOrder,drawOrder,readOrder,byteComparisons:v.totalByteComparisons,foregroundPixelsMatched:v.foregroundPixelsMatched,backgroundPixelsMatched:v.backgroundPixelsMatched,returnBytesIdentical:v.returnBytesIdentical,checksums:[v.firstHash,v.secondHash,v.returnHash],glObjectsDeleted:v.glObjectsDeleted,eglRetired:true,javaCallerRetained:true,observedEvents:v.eventCount,translatedArm64NativeVaoVerified:true,nativeArm64RuntimeVerified:false,arbitraryVertexFormatsVerified:false,arbitraryIndexFormatsVerified:false,instancedRenderingVerified:false,physicalGpuVerified:false,crossContextSharingVerified:false,nativeWindowPresentationVerified:false,vaoPerformanceVerified:false,translationPerformanceVerified:false,gameVaoPathTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppVaoArchiveNegatives(r,prior){
 let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x));const at=(x,path)=>path.reduce((v,k)=>v[k],x);
 const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyArmAppVaoArchive(copy,prior)}catch(e){err=e}if(!err?.message.startsWith("ARM APP VAO: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
 const walk=(v,path)=>{
  if(v===null||typeof v!=="object")return;
  if(Array.isArray(v)){trial(path,a=>a.push(null));for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}}
  else{trial(path,a=>a.unexpectedRawField=1);for(const k of Object.keys(v))trial(path,a=>delete a[k]);}
  for(const [k,x] of Object.entries(v)){if(x!==null&&typeof x==="object")walk(x,[...path,k]);else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});}
 };walk(r,[]);return rejected;
}

const armAppVaoRecord=JSON.parse(readFileSync(new URL("./evidence/47637689895.json",import.meta.url),"utf8"));
const armAppVaoArchive=verifyArmAppVaoArchive(armAppVaoRecord,armAppPackRecord);
const armAppVaoNegatives=checkArmAppVaoArchiveNegatives(armAppVaoRecord,armAppPackRecord);
// Batch 70: native ES3 uniform block reflection, indexed ranges and isolated patch.
function verifyArmAppUboArchive(r,prior){
 const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP UBO: "+msg)};
 const equal=(x,y,p)=>{
  if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
  assert(Array.isArray(x)===Array.isArray(y),p);
  const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
  for(const k of yk)equal(x[k],y[k],p+"."+k);
 };
 const fields=(ks,v)=>Object.fromEntries(ks.split(" ").map(k=>[k,v]));
 const sourceRevision="56d22d12ff884c562b39b2dc1c7e2da989227d0d",run=47639492583;
 assert(prior.run===47637689895&&prior.aggregate.guestIdentity.abi==="x86_64"&&prior.aggregate.packageIdentity.elfMachine===183,"translated environment reference");
 const envKeys=["libpulseRepair","emulatorProvisionExitCode","runtimeDiagnostic","emulatorVersion","accelerationUsable","publicSdkInventory","ndkInventory","guestIdentity","translationAdmission","installExitCode","installSuccessMarker","packageAbiQueryExitCode"];
 const env=JSON.parse(JSON.stringify(Object.fromEntries(envKeys.map(k=>[k,prior.aggregate[k]]))));
 env.publicSdkInventory.availableGiBAtStart=83;
 const side=8,bytes=side*side*4,blockBytes=2*4*4,offsetA=4096,offsetB=8192,storeBytes=offsetB+blockBytes,patchBytes=4*4,alignment=1;
 assert(alignment>0&&alignment<=offsetA&&offsetA%alignment===0&&offsetB%alignment===0&&offsetA+blockBytes<offsetB&&offsetB+patchBytes<=storeBytes,"bounded aligned ranges");
 const palettes=[[[255,0,0,255],[0,255,0,255]],[[0,0,255,255],[255,255,255,255]],[[255,255,0,255],[255,255,255,255]]];
 const pixels=g=>Array.from({length:bytes},(_,i)=>palettes[g][Math.floor(i/4)%side<side/2?0:1][i%4]);
 const hash=p=>p.reduce((h,b)=>Math.imul(h^b,16777619)>>>0,2166136261);
 const first=pixels(0),second=pixels(1),patched=pixels(2),returned=pixels(0),trace=Array.from({length:42},(_,i)=>i+1);
 const cmp={returnBytesIdentical:0,secondRightUnchangedBytes:0,secondLeftChangedRgbBytes:0,secondLeftUnchangedAlphaBytes:0};
 for(let i=0;i<bytes;i++){
  if(first[i]===returned[i])cmp.returnBytesIdentical++;
  if(Math.floor(i/4)%side>=side/2){assert(second[i]===patched[i],"right preserved");cmp.secondRightUnchangedBytes++}
  else if(i%4===3){assert(second[i]===patched[i],"alpha preserved");cmp.secondLeftUnchangedAlphaBytes++}
  else{assert(second[i]!==patched[i],"left RGB changed");cmp.secondLeftChangedRgbBytes++}
 }
 const native={machine:183,pointerBytes:8,uidMatches:1,pidMatches:1,tidMatches:1,displayInitialized:1,apiBound:1,rgbaPbufferConfigVerified:1,pbufferCreated:1,pbufferDimensionsVerified:1,contextCreated:1,clientVersionAdmitted:1,currentBindingVerified:1,glMajorAdmitted:1,compiledShaders:2,linkedProgram:1,targetTextureCreated:1,framebufferComplete:1,uniformBlockBytes:blockBytes,uniformMembers:2,fragmentBlockVerified:1,initialBlockBindingZero:1,leftOffset:0,rightOffset:16,memberLayoutVerified:1,offsetAlignment:alignment,alignmentAdmitted:1,emptyVaoCreated:1,uniformBufferCreated:1,bufferBytes:storeBytes,initialUploadBytes:storeBytes,firstRangeOffset:offsetA,secondRangeOffset:offsetB,rangeBytes:blockBytes,initialIndexedBindingsZero:1,rangeBindings:2,blockRemaps:3,indexedRangeChecks:8,genericUnboundChecks:4,blockBindingChecks:4,subDataUpdates:1,subDataBytes:patchBytes,draws:4,readbacks:4,firstMatches:bytes,firstHash:hash(first),secondMatches:bytes,secondHash:hash(second),patchedMatches:bytes,patchedHash:hash(patched),returnMatches:bytes,returnHash:hash(returned),totalByteComparisons:bytes*4,...cmp,indexedBindingsCleared:2,glObjectsDeleted:7,glErrorsAbsent:1,bindingReleased:1,contextDestroyed:1,surfaceDestroyed:1,displayTerminated:1,callerRetained:1,eventCount:42};
 const expected={run,job:146050354810,sourceRevision,aggregate:{schema:1,evidenceKind:"owned_single_x86_64_app_translated_arm64_native_ubo",run:String(run),sourceRevision,
 ...fields("gameApkBuilt gameApkInstalled privateAssetsUsed externalProbeTargets sharedGameplayVerified physicalPhonePairVerified nativeArm64Verified vulkanPresentationVerified physicalDisplayVerified screenshotsRetained nativeWindowPresentationVerified physicalGpuVerified crossContextSharingVerified arbitraryUniformLayoutsVerified invalidAlignmentCommandsTested untouchedBufferPaddingReadbackVerified uboPerformanceVerified generalEs3CompatibilityVerified gameUboPathTested rawGlNamesRetained rawPixelBytesRetained nativeArmGuestBootVerified translationPerformanceVerified rawProcessIdsRetained",false),
 ...fields("syntheticApkBuilt syntheticApkInstalled nativeEs3PbufferContextVerified nativeUniformReflectionVerified nativeUniformRangeRemapAndPatchVerified nativeUboRetirementVerified appResultObserved probeCompleted translationAdvertisementVerified arm64InstallAttempted installedArm64AbiSelected translatedArm64NativeUboVerified",true),
 ...env,packageIdentity:{elfMachine:183,elfClassBits:64,elfType:3,nativeLibraryEntries:1,eglGles3DependenciesVerified:true,librarySha256:"987da50204dad1907d52d69f3bad3e39e14a11e1c58cc6f8f0ea3eeee66fbb54",apkSha256:"88e9dadf1ac118260ff698b1084a7ab3f9a4efa41227d1a83a0bd4ed75be4562"},
 application:{outcome:"pass",identityVerified:true,libraryLoaded:true,javaCallerRetained:true,native,trace},instrumentationResultCode:-1,outcome:"arm64_app_native_ubo_reflected_ranges_remap_patch_retirement_via_translation_verified"},
 oracleSelfTest:{negativeControlsRejected:240,...fields("oracleSelfTestPassed arm64MachineAndCallerTidRequired x86GuestAndBridgeAdvertisementRequired arm64PackageSelectionRequired pbufferAndCurrentContextRequired es3FramebufferAndProgramRequired std140RangesAndExactABBPatchedAReadbacksRequired uboBindingsAndContextRetirementRequired enumNamespaceCollisionRejected alignmentPredicateVerified partialNotPromoted",true)},
 inventorySelfTest:{...fields("inventoryOraclePassed noBundledRetry incompletePackageRejected missingPackageFailureStops initialDataLayoutOraclePassed missingOrAmbiguousDataRejected",true),rawSdkOutputRetained:false}};
 equal(r,expected,"record");
 const a=r.aggregate,app=a.application,v=app.native,p=a.packageIdentity;
 let display=false,surface=false,context=false,bound=false,es3=false,objects=0,reflected=false,members=false,admitted=false,ranges=0,slot=0,remaps=0,patches=0,checks=0,draws=0,reads=0,compared=false,cleared=0;
 const drawOrder=[],readOrder=[],bindingOrder=[];
 for(const e of app.trace){
  if(e===2){assert(!display,"display");display=true}
  if(e===5){assert(display&&!surface,"surface");surface=true}
  if(e===6){assert(display&&!context,"context");context=true}
  if(e===7){assert(context&&surface&&!bound,"current binding");bound=true}
  if(e===8){assert(bound&&!es3,"ES3 admission");es3=true}
  if(e>=9&&e<=12){assert(es3&&bound,"owned GL object");objects+=e===9?2:1}
  if(e===13){assert(objects===5&&!reflected,"block reflection");reflected=true}
  if(e===14){assert(reflected&&!members,"member reflection");members=true}
  if(e===15){assert(members&&!admitted,"runtime alignment admitted");admitted=true}
  if(e===16||e===17){assert(admitted&&bound&&ranges===0,"create owned VAO/UBO");objects++}
  if(e===18){assert(objects===7&&admitted&&ranges===0&&slot===0,"two indexed bindings");ranges=2}
  if(e>=19&&e<=34){
   const epoch=Math.floor((e-19)/4),stage=(e-19)%4,wanted=epoch===0||epoch===3?1:2,label=["A","B","B-patched","A"][epoch];
   if(stage===0){assert(bound&&ranges===2&&checks===epoch&&draws===epoch&&reads===epoch,"remap or isolated patch before query");
    if(epoch===2){assert(slot===2&&remaps===2&&patches===0,"patch B without remap");patches++}
    else{slot=wanted;remaps++}
   }
   if(stage===1){assert(slot===wanted&&ranges===2&&checks===draws&&draws===reads,"check both indexed ranges and selected block");checks++;bindingOrder.push(slot)}
   if(stage===2){assert(checks===draws+1&&draws===reads&&slot===wanted,"draw after checks");draws++;drawOrder.push(label)}
   if(stage===3){assert(draws===reads+1&&checks===draws,"exact readback");reads++;readOrder.push(label)}
  }
  if(e===35){assert(reads===4&&remaps===3&&patches===1&&slot===1,"compare A return and B isolation");compared=true}
  if(e===36){assert(compared&&ranges===2,"clear indexed bindings before deleting UBO");cleared=ranges;ranges=0}
  if(e===37){assert(bound&&compared&&cleared===2&&objects===7,"retire GL objects");objects=0}
  if(e===38){assert(bound&&!objects&&!ranges,"unbind");bound=false}
  if(e===39){assert(context&&!bound,"destroy context");context=false}
  if(e===40){assert(surface&&!bound,"destroy surface");surface=false}
  if(e===41){assert(display&&!context&&!surface&&!bound,"terminate display");display=false}
  if(e===42){assert(!display&&!bound&&!objects,"caller retained after retirement")}
 }
 assert(!display&&!surface&&!context&&!bound&&!objects&&!ranges&&reflected&&members&&admitted&&compared&&cleared===2&&remaps===3&&patches===1&&checks===4&&draws===4&&reads===4&&bindingOrder.join(",")==="1,2,2,1"&&drawOrder.join(",")==="A,B,B-patched,A"&&readOrder.join(",")===drawOrder.join(",")&&v.rangeBindings===cleared&&v.indexedBindingsCleared===cleared&&v.blockRemaps===remaps&&v.subDataUpdates===patches&&v.subDataBytes===patchBytes&&v.indexedRangeChecks===checks*2&&v.genericUnboundChecks===checks&&v.blockBindingChecks===checks&&v.draws===draws&&v.readbacks===reads&&v.firstMatches+v.secondMatches+v.patchedMatches+v.returnMatches===v.totalByteComparisons&&v.totalByteComparisons===reads*bytes&&v.returnBytesIdentical===bytes&&v.firstHash===v.returnHash&&new Set([v.firstHash,v.secondHash,v.patchedHash]).size===3&&v.secondRightUnchangedBytes+v.secondLeftChangedRgbBytes+v.secondLeftUnchangedAlphaBytes===bytes&&v.compiledShaders+v.linkedProgram+v.targetTextureCreated+v.framebufferComplete+v.emptyVaoCreated+v.uniformBufferCreated===v.glObjectsDeleted&&v.machine===p.elfMachine&&v.pointerBytes*8===p.elfClassBits&&p.eglGles3DependenciesVerified&&v.uidMatches===1&&v.pidMatches===1&&v.tidMatches===1&&v.callerRetained===1&&app.javaCallerRetained&&app.trace.length===v.eventCount,"UBO reflection, ranges, remap, patch and retirement accounting");
 return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,uidPidTidMatches:true,eglGles3DependenciesVerified:true,es3ContextVerified:true,uniformBlockBytes:v.uniformBlockBytes,uniformMembers:v.uniformMembers,memberOffsets:[v.leftOffset,v.rightOffset],observedOffsetAlignment:v.offsetAlignment,bufferBytes:v.bufferBytes,rangeOffsets:[v.firstRangeOffset,v.secondRangeOffset],rangeBytes:v.rangeBytes,rangeBindings:v.rangeBindings,blockRemaps:remaps,indexedRangeChecks:v.indexedRangeChecks,genericUnboundChecks:v.genericUnboundChecks,blockBindingChecks:v.blockBindingChecks,subDataUpdates:patches,subDataBytes:v.subDataBytes,draws,readbacks:reads,bindingOrder,drawOrder,readOrder,byteComparisons:v.totalByteComparisons,returnBytesIdentical:v.returnBytesIdentical,secondRightUnchangedBytes:v.secondRightUnchangedBytes,secondLeftChangedRgbBytes:v.secondLeftChangedRgbBytes,secondLeftUnchangedAlphaBytes:v.secondLeftUnchangedAlphaBytes,checksums:[v.firstHash,v.secondHash,v.patchedHash,v.returnHash],indexedBindingsCleared:cleared,glObjectsDeleted:v.glObjectsDeleted,eglRetired:true,javaCallerRetained:true,observedEvents:v.eventCount,translatedArm64NativeUboVerified:true,nativeArm64RuntimeVerified:false,arbitraryUniformLayoutsVerified:false,invalidAlignmentCommandsTested:false,untouchedBufferPaddingReadbackVerified:false,physicalGpuVerified:false,crossContextSharingVerified:false,nativeWindowPresentationVerified:false,uboPerformanceVerified:false,translationPerformanceVerified:false,gameUboPathTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppUboArchiveNegatives(r,prior){
 let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x));const at=(x,path)=>path.reduce((v,k)=>v[k],x);
 const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyArmAppUboArchive(copy,prior)}catch(e){err=e}if(!err?.message.startsWith("ARM APP UBO: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
 const walk=(v,path)=>{
  if(v===null||typeof v!=="object")return;
  if(Array.isArray(v)){trial(path,a=>a.push(null));for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}}
  else{trial(path,a=>a.unexpectedRawField=1);for(const k of Object.keys(v))trial(path,a=>delete a[k]);}
  for(const [k,x] of Object.entries(v)){if(x!==null&&typeof x==="object")walk(x,[...path,k]);else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});}
 };walk(r,[]);return rejected;
}

const armAppUboRecord=JSON.parse(readFileSync(new URL("./evidence/47639492583.json",import.meta.url),"utf8"));
const armAppUboArchive=verifyArmAppUboArchive(armAppUboRecord,armAppVaoRecord);
const armAppUboNegatives=checkArmAppUboArchiveNegatives(armAppUboRecord,armAppVaoRecord);
// Batch 71 attempt 1: installed synthetic package, no valid instrumentation report.
function verifyArmAppInstanceIncompleteArchive(r,prior){
 const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP INSTANCE INCOMPLETE: "+msg)};
 const equal=(x,y,p)=>{
  if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
  assert(Array.isArray(x)===Array.isArray(y),p);
  const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
  for(const k of yk)equal(x[k],y[k],p+"."+k);
 };
 const fields=(ks,v)=>Object.fromEntries(ks.split(" ").map(k=>[k,v]));
 const sourceRevision="b819ae50c6bfc7e2c8ebece87a685768efbd22dd",run=47641248074;
 assert(prior.run===47639492583&&prior.aggregate.guestIdentity.abi==="x86_64"&&prior.aggregate.packageIdentity.elfMachine===183,"translated environment reference");
 const envKeys=["libpulseRepair","emulatorProvisionExitCode","runtimeDiagnostic","emulatorVersion","accelerationUsable","publicSdkInventory","ndkInventory","guestIdentity","translationAdmission","installExitCode","installSuccessMarker","packageAbiQueryExitCode"];
 const env=JSON.parse(JSON.stringify(Object.fromEntries(envKeys.map(k=>[k,prior.aggregate[k]]))));
 const expected={run,job:146055923493,sourceRevision,aggregate:{schema:1,evidenceKind:"owned_single_x86_64_app_translated_arm64_native_instance",run:String(run),sourceRevision,
 ...fields("gameApkBuilt gameApkInstalled privateAssetsUsed externalProbeTargets sharedGameplayVerified physicalPhonePairVerified nativeArm64Verified vulkanPresentationVerified physicalDisplayVerified screenshotsRetained nativeEs3PbufferContextVerified nativeInstanceDivisorVerified nativeInstancedAndZeroDrawVerified nativeInstanceRetirementVerified nativeWindowPresentationVerified physicalGpuVerified crossContextSharingVerified arbitraryVertexFormatsVerified indexedInstancingVerified indirectInstancingVerified instancePerformanceVerified generalEs3CompatibilityVerified gameInstancePathTested rawGlNamesRetained rawPixelBytesRetained appResultObserved probeCompleted translatedArm64NativeInstanceVerified nativeArmGuestBootVerified translationPerformanceVerified rawProcessIdsRetained",false),
 ...fields("syntheticApkBuilt syntheticApkInstalled translationAdvertisementVerified arm64InstallAttempted installedArm64AbiSelected",true),
 ...env,packageIdentity:{elfMachine:183,elfClassBits:64,elfType:3,nativeLibraryEntries:1,eglGles3DependenciesVerified:true,librarySha256:"3c392ee5d7320c429783e02ad51685a4f3d84f51ad5101a90dd0eafb91c42d89",apkSha256:"c31ee59cbdfb100236a70659ae9c17788187957fd97f0a70e68bd71266641096"},
 failureStage:"native_instance_instrumentation",outcome:"report_missing_or_ambiguous"},
 oracleSelfTest:{negativeControlsRejected:212,...fields("oracleSelfTestPassed arm64MachineAndCallerTidRequired x86GuestAndBridgeAdvertisementRequired arm64PackageSelectionRequired pbufferAndCurrentContextRequired es3FramebufferAndProgramRequired divisorTransitionsAndExactFourReadbacksRequired instanceBufferAndContextRetirementRequired enumNamespaceCollisionRejected partialNotPromoted",true)},
 inventorySelfTest:{...fields("inventoryOraclePassed noBundledRetry incompletePackageRejected missingPackageFailureStops initialDataLayoutOraclePassed missingOrAmbiguousDataRejected",true),rawSdkOutputRetained:false}};
 equal(r,expected,"record");
 const a=r.aggregate,p=a.packageIdentity;
 assert(a.syntheticApkBuilt&&a.syntheticApkInstalled&&a.installedArm64AbiSelected&&a.translationAdvertisementVerified&&a.installExitCode===0&&a.installSuccessMarker&&a.packageAbiQueryExitCode===0&&p.elfMachine===183&&p.elfClassBits===64&&p.nativeLibraryEntries===1&&p.eglGles3DependenciesVerified,"observed package admission");
 assert(a.failureStage==="native_instance_instrumentation"&&a.outcome==="report_missing_or_ambiguous"&&!Object.hasOwn(a,"application")&&!Object.hasOwn(a,"instrumentationResultCode")&&!a.appResultObserved&&!a.probeCompleted&&!a.nativeEs3PbufferContextVerified&&!a.nativeInstanceDivisorVerified&&!a.nativeInstancedAndZeroDrawVerified&&!a.nativeInstanceRetirementVerified&&!a.translatedArm64NativeInstanceVerified,"no valid application result; no promotion of source fixtures");
 return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,eglGles3DependenciesVerified:true,syntheticApkBuilt:true,syntheticApkInstalled:true,failureStage:a.failureStage,outcome:a.outcome,appResultObserved:false,instrumentationResultCodeObserved:false,nativeExecutionStageLocalized:false,nativeEs3ContextVerified:false,instanceDivisorVerified:false,instancedAndZeroDrawVerified:false,instanceRetirementVerified:false,translatedArm64NativeInstanceVerified:false,rootCauseEstablished:false,nativeArm64RuntimeVerified:false,physicalGpuVerified:false,gameInstancePathTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppInstanceIncompleteArchiveNegatives(r,prior){
 let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x));const at=(x,path)=>path.reduce((v,k)=>v[k],x);
 const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyArmAppInstanceIncompleteArchive(copy,prior)}catch(e){err=e}if(!err?.message.startsWith("ARM APP INSTANCE INCOMPLETE: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
 const walk=(v,path)=>{
  if(v===null||typeof v!=="object")return;
  if(Array.isArray(v)){trial(path,a=>a.push(null));for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}}
  else{trial(path,a=>a.unexpectedRawField=1);for(const k of Object.keys(v))trial(path,a=>delete a[k]);}
  for(const [k,x] of Object.entries(v)){if(x!==null&&typeof x==="object")walk(x,[...path,k]);else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});}
 };walk(r,[]);
 trial(["aggregate"],a=>{a.application={outcome:"pass",native:{instancedDrawCommands:4,totalByteComparisons:1024},trace:[]};});
 trial(["aggregate"],a=>{a.instrumentationResultCode=-1;});
 trial(["aggregate"],a=>{a.appResultObserved=true;a.probeCompleted=true;a.translatedArm64NativeInstanceVerified=true;a.outcome="arm64_app_native_instance_divisor_changes_zero_draw_retirement_via_translation_verified";});
 return rejected;
}

const armAppInstanceIncompleteRecord=JSON.parse(readFileSync(new URL("./evidence/47641248074.json",import.meta.url),"utf8"));
const armAppInstanceIncompleteArchive=verifyArmAppInstanceIncompleteArchive(armAppInstanceIncompleteRecord,armAppUboRecord);
const armAppInstanceIncompleteNegatives=checkArmAppInstanceIncompleteArchiveNegatives(armAppInstanceIncompleteRecord,armAppUboRecord);
// Batch 71a: localized divisor query assertion, not an instanced draw result.
function verifyArmAppInstanceDiagnosticArchive(r,prior,sites){
 const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP INSTANCE DIAGNOSTIC: "+msg)};
 const equal=(x,y,p)=>{
  if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
  assert(Array.isArray(x)===Array.isArray(y),p);
  const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
  for(const k of yk)equal(x[k],y[k],p+"."+k);
 };
 const fields=(ks,v)=>Object.fromEntries(ks.split(" ").map(k=>[k,v]));
 const sourceRevision="d1490b27a664304c2f52a769dd3f30b4016437f3",run=47643072528;
 assert(prior.run===47641248074&&prior.aggregate.outcome==="report_missing_or_ambiguous"&&!prior.aggregate.appResultObserved&&prior.aggregate.packageIdentity.elfMachine===183,"prior incomplete attempt");
 const envKeys=["libpulseRepair","emulatorProvisionExitCode","runtimeDiagnostic","emulatorVersion","accelerationUsable","publicSdkInventory","ndkInventory","guestIdentity","translationAdmission","installExitCode","installSuccessMarker","packageAbiQueryExitCode"];
 const env=JSON.parse(JSON.stringify(Object.fromEntries(envKeys.map(k=>[k,prior.aggregate[k]]))));
 env.publicSdkInventory.availableGiBAtStart=87;
 const phase=16,offset=3,lastCheckpoint=phase+offset,checkpointCount=lastCheckpoint+1,check=7,index=1,property=7;
 assert(sites.schema===1&&sites.checks.length===53&&sites.checks.every((s,i)=>s.id===i+1)&&sites.checks[check-1].expression==="v==expected"&&sites.attributeProperties[property]==="divisor"&&sites.nativeCheckpointOffset===offset&&sites.attributeIndexNone===3,"pinned source site map");
 const expected={run,job:146061660853,sourceRevision,aggregate:{schema:1,evidenceKind:"owned_single_x86_64_app_translated_arm64_native_instance",run:String(run),sourceRevision,
 ...fields("gameApkBuilt gameApkInstalled privateAssetsUsed externalProbeTargets sharedGameplayVerified physicalPhonePairVerified nativeArm64Verified vulkanPresentationVerified physicalDisplayVerified screenshotsRetained nativeEs3PbufferContextVerified nativeInstanceDivisorVerified nativeInstancedAndZeroDrawVerified nativeInstanceRetirementVerified nativeWindowPresentationVerified physicalGpuVerified crossContextSharingVerified arbitraryVertexFormatsVerified indexedInstancingVerified indirectInstancingVerified instancePerformanceVerified generalEs3CompatibilityVerified gameInstancePathTested rawGlNamesRetained rawPixelBytesRetained probeCompleted translatedArm64NativeInstanceVerified nativeArmGuestBootVerified translationPerformanceVerified rawProcessIdsRetained rawInstrumentationOutputRetained",false),
 ...fields("syntheticApkBuilt syntheticApkInstalled translationAdvertisementVerified arm64InstallAttempted installedArm64AbiSelected appResultObserved instrumentationDiagnosticEnabled instrumentationTransportExitZero checkpointReportConsistent",true),
 ...env,packageIdentity:{elfMachine:183,elfClassBits:64,elfType:3,nativeLibraryEntries:1,eglGles3DependenciesVerified:true,librarySha256:"a5f9059fc113eaa38852397782125e2c28cc8317ef8fa7a85fc500d79419db74",apkSha256:"f548adb7727aab7182e94e72ba744e5d46b0fa74d4107082643b6ddf02019323"},
 instrumentationStatus:{reportMarkerCategory:"single_candidate",completionCodeCategory:"canceled",checkpointSequenceValid:true,checkpointCount,lastCheckpoint,lastNativePhase:phase,processCrashMarkerObserved:false,instrumentationFailedMarkerObserved:false,rawOutputRetained:false},
 application:{outcome:"incomplete",identityVerified:true,libraryLoaded:true,javaCallerRetained:true,native:{},trace:[],lastCompletedPhase:phase,nativeDiagnostic:{lastCompletedPhase:phase,failedCheck:check,attributeIndex:index,attributeProperty:property}},instrumentationResultCode:0,failureStage:"native_instance_instrumentation",outcome:"native_instance_oracle_failed"},
 oracleSelfTest:{negativeControlsRejected:230,...fields("oracleSelfTestPassed arm64MachineAndCallerTidRequired x86GuestAndBridgeAdvertisementRequired arm64PackageSelectionRequired pbufferAndCurrentContextRequired es3FramebufferAndProgramRequired divisorTransitionsAndExactFourReadbacksRequired instanceBufferAndContextRetirementRequired enumNamespaceCollisionRejected boundedCheckpointClassifierVerified failedAssertionDiagnosticVerified partialNotPromoted",true)},
 inventorySelfTest:{...fields("inventoryOraclePassed noBundledRetry incompletePackageRejected missingPackageFailureStops initialDataLayoutOraclePassed missingOrAmbiguousDataRejected",true),rawSdkOutputRetained:false}};
 equal(r,expected,"record");
 const a=r.aggregate,p=a.packageIdentity,s=a.instrumentationStatus,app=a.application,d=app.nativeDiagnostic;
 assert(a.syntheticApkBuilt&&a.syntheticApkInstalled&&a.installedArm64AbiSelected&&a.translationAdvertisementVerified&&a.installExitCode===0&&a.installSuccessMarker&&a.packageAbiQueryExitCode===0&&p.elfMachine===183&&p.elfClassBits===64&&p.nativeLibraryEntries===1&&p.eglGles3DependenciesVerified,"observed package admission");
 assert(a.instrumentationTransportExitZero&&a.appResultObserved&&a.checkpointReportConsistent&&s.checkpointSequenceValid&&s.checkpointCount===s.lastCheckpoint+1&&s.lastCheckpoint===s.lastNativePhase+offset&&s.lastNativePhase===app.lastCompletedPhase&&app.lastCompletedPhase===d.lastCompletedPhase&&d.lastCompletedPhase===16&&d.failedCheck===7&&d.attributeIndex===1&&d.attributeProperty===7&&s.reportMarkerCategory==="single_candidate"&&s.completionCodeCategory==="canceled"&&a.instrumentationResultCode===0&&!s.processCrashMarkerObserved&&!s.instrumentationFailedMarkerObserved,"localized canceled report, not missing report");
 assert(app.outcome==="incomplete"&&app.identityVerified&&app.libraryLoaded&&app.javaCallerRetained&&!Object.keys(app.native).length&&!app.trace.length&&!a.probeCompleted&&!a.nativeEs3PbufferContextVerified&&!a.nativeInstanceDivisorVerified&&!a.nativeInstancedAndZeroDrawVerified&&!a.nativeInstanceRetirementVerified&&!a.translatedArm64NativeInstanceVerified,"no partial promotion or explicit retirement claim");
 return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,eglGles3DependenciesVerified:true,syntheticApkBuilt:true,syntheticApkInstalled:true,appResultObserved:true,javaCallerRetained:true,instrumentationResultCode:0,checkpointCount:s.checkpointCount,lastCheckpoint:s.lastCheckpoint,lastCompletedNativePhase:d.lastCompletedPhase,failedCheck:d.failedCheck,checkExpression:sites.checks[d.failedCheck-1].expression,attributeIndex:d.attributeIndex,attributeProperty:sites.attributeProperties[d.attributeProperty],expectedDivisorFromSource:1,actualDivisorRetained:false,queryGlErrorRetained:false,processCrashMarkerObserved:false,instancedDrawPhaseReached:false,nativeExecutionStageLocalized:true,rootCauseEstablished:false,nativeEs3ContextVerified:false,instanceDivisorVerified:false,instancedAndZeroDrawVerified:false,instanceRetirementVerified:false,translatedArm64NativeInstanceVerified:false,nativeArm64RuntimeVerified:false,physicalGpuVerified:false,gameInstancePathTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppInstanceDiagnosticArchiveNegatives(r,prior,sites){
 let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x));const at=(x,path)=>path.reduce((v,k)=>v[k],x);
 const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyArmAppInstanceDiagnosticArchive(copy,prior,sites)}catch(e){err=e}if(!err?.message.startsWith("ARM APP INSTANCE DIAGNOSTIC: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
 const walk=(v,path)=>{
  if(v===null||typeof v!=="object")return;
  if(Array.isArray(v)){trial(path,a=>a.push(null));for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}}
  else{trial(path,a=>a.unexpectedRawField=1);for(const k of Object.keys(v))trial(path,a=>delete a[k]);}
  for(const [k,x] of Object.entries(v)){if(x!==null&&typeof x==="object")walk(x,[...path,k]);else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});}
 };walk(r,[]);
 trial(["aggregate","application","native"],a=>a.instancedDrawCommands=4);
 trial(["aggregate","application","trace"],a=>a.push(...Array.from({length:41},(_,i)=>i+1)));
 trial(["aggregate","application","nativeDiagnostic"],a=>a.actualDivisor=0);
 trial(["aggregate"],a=>{a.probeCompleted=true;a.translatedArm64NativeInstanceVerified=true;a.outcome="arm64_app_native_instance_divisor_changes_zero_draw_retirement_via_translation_verified";});
 for(const change of [s=>s.checks[6].expression="v!=expected",s=>s.attributeProperties[7]="stride",s=>s.nativeCheckpointOffset=2]){
  const bad=clone(sites);change(bad);let err;try{verifyArmAppInstanceDiagnosticArchive(r,prior,bad)}catch(e){err=e}
  if(!err?.message.startsWith("ARM APP INSTANCE DIAGNOSTIC: "))throw Error("site mapping mutation accepted");rejected++;
 }
 return rejected;
}

const armAppInstanceDiagnosticRecord=JSON.parse(readFileSync(new URL("./evidence/47643072528.json",import.meta.url),"utf8"));
const armAppInstanceDiagnosticSites=JSON.parse(readFileSync(new URL("./evidence/batch71a-diagnostic-sites.json",import.meta.url),"utf8"));
const armAppInstanceDiagnosticArchive=verifyArmAppInstanceDiagnosticArchive(armAppInstanceDiagnosticRecord,armAppInstanceIncompleteRecord,armAppInstanceDiagnosticSites);
const armAppInstanceDiagnosticNegatives=checkArmAppInstanceDiagnosticArchiveNegatives(armAppInstanceDiagnosticRecord,armAppInstanceIncompleteRecord,armAppInstanceDiagnosticSites);
// Batch 71b: both guarded query paths return zero, no draw reached.
function verifyArmAppInstanceDivisorComparisonArchive(r,prior,categories){
 const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP INSTANCE DIVISOR COMPARISON: "+msg)};
 const equal=(x,y,p)=>{
  if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
  assert(Array.isArray(x)===Array.isArray(y),p);
  const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
  for(const k of yk)equal(x[k],y[k],p+"."+k);
 };
 const clone=x=>JSON.parse(JSON.stringify(x));
 const sourceRevision="4c790c0b57ab23736dbd30450a8b3d4d23a9f485",run=47644859248;
 assert(prior.run===47643072528&&prior.aggregate.outcome==="native_instance_oracle_failed"&&prior.aggregate.application.nativeDiagnostic.failedCheck===7&&prior.aggregate.application.nativeDiagnostic.lastCompletedPhase===16&&prior.aggregate.application.nativeDiagnostic.attributeIndex===1&&prior.aggregate.application.nativeDiagnostic.attributeProperty===7,"prior localized failure");
 const expected=clone(prior);
 Object.assign(expected,{run,job:146067332779,sourceRevision});
 Object.assign(expected.aggregate,{run:String(run),sourceRevision,divisorComparisonDiagnosticEnabled:true});
 Object.assign(expected.aggregate.packageIdentity,{librarySha256:"3ff1fd7a274acb71f045cf2554fc35d5f6dac657312a1842be3a86dbf194a157",apkSha256:"d4818cb118c64364acdab1d9175b0658b7c1b38f7371311ded728aee058dd702"});
 Object.assign(expected.aggregate.application.nativeDiagnostic,{divisorExpectedCategory:3,divisorNativeCategory:2,divisorNativeErrorCategory:1,divisorJavaStatus:4,divisorJavaCategory:2,divisorJavaErrorCategory:1});
 Object.assign(expected.oracleSelfTest,{negativeControlsRejected:242,boundedDivisorComparisonVerified:true,javaComparisonCannotOverrideNativeFailure:true});
 equal(r,expected,"record");
 equal(categories,{schema:1,scope:"Batch 71b bounded observation categories; never full acceptance on failed native query",divisorCategories:{0:"not_observed",1:"initial_sentinel_minus_one",2:"zero",3:"one",4:"two",5:"other"},errorCategories:{0:"not_observed",1:"no_error",2:"invalid_enum",3:"invalid_value",4:"invalid_operation",5:"other"},javaStatus:{0:"not_applicable",1:"native_binding_guard_before_failed",2:"java_identity_or_binding_guard_failed",3:"java_prequery_error",4:"java_query_observed_with_binding_guards",5:"java_binding_guard_after_failed",6:"java_exception",7:"jni_exception_or_invalid_callback_result",8:"native_binding_guard_after_failed"},qualification:"Same owned Java caller/TID, current non-null Java EGL bindings retained, matching current VAO/program names in memory, original native EGL/GL bindings before/after. Not cross-ABI EGL handle equivalence or proof of GPU state. Original native failure remains failure even if Java matches."},"pinned category map");
 const a=r.aggregate,app=a.application,d=app.nativeDiagnostic,s=a.instrumentationStatus;
 assert(a.syntheticApkBuilt&&a.syntheticApkInstalled&&a.installedArm64AbiSelected&&a.translationAdvertisementVerified&&a.packageIdentity.elfMachine===183&&a.guestIdentity.abi==="x86_64"&&a.guestIdentity.kernel==="x86_64","admitted translated app");
 assert(a.appResultObserved&&a.instrumentationTransportExitZero&&a.instrumentationResultCode===0&&a.checkpointReportConsistent&&s.checkpointSequenceValid&&s.checkpointCount===20&&s.lastCheckpoint===19&&s.lastNativePhase===16&&app.lastCompletedPhase===16&&d.lastCompletedPhase===16&&d.failedCheck===7&&d.attributeIndex===1&&d.attributeProperty===7,"observed localized canceled report");
 const expectedDivisor=categories.divisorCategories[d.divisorExpectedCategory],nativeDivisor=categories.divisorCategories[d.divisorNativeCategory],javaDivisor=categories.divisorCategories[d.divisorJavaCategory],nativeError=categories.errorCategories[d.divisorNativeErrorCategory],javaError=categories.errorCategories[d.divisorJavaErrorCategory],javaStatus=categories.javaStatus[d.divisorJavaStatus];
 assert(expectedDivisor==="one"&&nativeDivisor==="zero"&&javaDivisor==="zero"&&nativeError==="no_error"&&javaError==="no_error"&&javaStatus==="java_query_observed_with_binding_guards","both query routes agree on zero without reported GL error");
 assert(app.identityVerified&&app.libraryLoaded&&app.javaCallerRetained&&app.outcome==="incomplete"&&!Object.keys(app.native).length&&!app.trace.length&&!a.probeCompleted&&!a.nativeEs3PbufferContextVerified&&!a.nativeInstanceDivisorVerified&&!a.nativeInstancedAndZeroDrawVerified&&!a.nativeInstanceRetirementVerified&&!a.translatedArm64NativeInstanceVerified&&!s.processCrashMarkerObserved&&!s.instrumentationFailedMarkerObserved,"not promoted to render or cleanup evidence");
 return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,appResultObserved:true,javaCallerRetained:true,instrumentationResultCode:0,checkpointCount:s.checkpointCount,lastCompletedNativePhase:d.lastCompletedPhase,failedCheck:d.failedCheck,attributeIndex:d.attributeIndex,attributeProperty:"divisor",expectedDivisor:1,nativeQueryDivisor:0,javaQueryDivisor:0,nativeQueryError:nativeError,javaQueryError:javaError,javaBindingGuardsVerified:true,bothQueriesAgree:true,bothQueriesMismatchExpected:true,rawCrossAbiEglHandleEquivalenceVerified:false,actualGpuDivisorStateVerified:false,instancedDrawPhaseReached:false,rootCauseEstablished:false,nativeInstanceDivisorVerified:false,instancedAndZeroDrawVerified:false,instanceRetirementVerified:false,translatedArm64NativeInstanceVerified:false,nativeArm64RuntimeVerified:false,physicalGpuVerified:false,gameInstancePathTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppInstanceDivisorComparisonArchiveNegatives(r,prior,categories){
 let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x));const at=(x,path)=>path.reduce((v,k)=>v[k],x);
 const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyArmAppInstanceDivisorComparisonArchive(copy,prior,categories)}catch(e){err=e}if(!err?.message.startsWith("ARM APP INSTANCE DIVISOR COMPARISON: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
 const walk=(v,path)=>{
  if(v===null||typeof v!=="object")return;
  if(Array.isArray(v)){trial(path,a=>a.push(null));for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}}
  else{trial(path,a=>a.unexpectedRawField=1);for(const k of Object.keys(v))trial(path,a=>delete a[k]);}
  for(const [k,x] of Object.entries(v)){if(x!==null&&typeof x==="object")walk(x,[...path,k]);else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});}
 };walk(r,[]);
 trial(["aggregate","application","native"],a=>a.instancedDrawCommands=4);
 trial(["aggregate","application","trace"],a=>a.push(...Array.from({length:41},(_,i)=>i+1)));
 trial(["aggregate","application","nativeDiagnostic"],a=>a.rawGlName=123);
 trial(["aggregate","application","nativeDiagnostic"],a=>{a.divisorJavaStatus=2;a.divisorJavaCategory=0;a.divisorJavaErrorCategory=0;});
 trial(["aggregate"],a=>{a.probeCompleted=true;a.translatedArm64NativeInstanceVerified=true;a.outcome="arm64_app_native_instance_divisor_changes_zero_draw_retirement_via_translation_verified";});
 for(const change of [s=>s.divisorCategories[2]="one",s=>s.divisorCategories[3]="zero",s=>s.errorCategories[1]="invalid_enum",s=>s.javaStatus[4]="not_applicable",s=>delete s.qualification]){
  const bad=clone(categories);change(bad);let err;try{verifyArmAppInstanceDivisorComparisonArchive(r,prior,bad)}catch(e){err=e}
  if(!err?.message.startsWith("ARM APP INSTANCE DIVISOR COMPARISON: "))throw Error("category mapping mutation accepted");rejected++;
 }
 return rejected;
}

const armAppInstanceDivisorComparisonRecord=JSON.parse(readFileSync(new URL("./evidence/47644859248.json",import.meta.url),"utf8"));
const armAppInstanceDivisorComparisonCategories=JSON.parse(readFileSync(new URL("./evidence/batch71b-divisor-diagnostic-categories.json",import.meta.url),"utf8"));
const armAppInstanceDivisorComparisonArchive=verifyArmAppInstanceDivisorComparisonArchive(armAppInstanceDivisorComparisonRecord,armAppInstanceDiagnosticRecord,armAppInstanceDivisorComparisonCategories);
const armAppInstanceDivisorComparisonNegatives=checkArmAppInstanceDivisorComparisonArchiveNegatives(armAppInstanceDivisorComparisonRecord,armAppInstanceDiagnosticRecord,armAppInstanceDivisorComparisonCategories);
// Batch 72: exact four instanced pixel epochs despite divisor query mismatch.
function verifyArmAppInstancePixelsArchive(r,prior,sites){
 const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP INSTANCE PIXELS: "+msg)};
 const equal=(x,y,p)=>{
  if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
  assert(Array.isArray(x)===Array.isArray(y),p);
  const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
  for(const k of yk)equal(x[k],y[k],p+"."+k);
 };
 const clone=x=>JSON.parse(JSON.stringify(x));
 const sourceRevision="d2a0e93ab26caf4e2ba8325d632adaeaf62ab71b",run=47646463588;
 assert(prior.run===47644859248&&prior.aggregate.outcome==="native_instance_oracle_failed"&&!prior.aggregate.probeCompleted&&prior.aggregate.application.nativeDiagnostic.divisorExpectedCategory===3&&prior.aggregate.application.nativeDiagnostic.divisorNativeCategory===2&&prior.aggregate.application.nativeDiagnostic.divisorJavaCategory===2,"prior failure stays incomplete");
 const expected=clone(prior),a=expected.aggregate;
 Object.assign(expected,{run,job:146072436389,sourceRevision});
 Object.assign(a,{run:String(run),sourceRevision,evidenceKind:"owned_single_x86_64_app_translated_arm64_instance_pixel_semantics",nativeEs3PbufferContextVerified:true,nativeDivisorQueriesMatchRequests:false,functionalInstanceObservationComplete:true,nativeInstancedPixelSemanticsVerified:true,nativeZeroInstancePixelsVerified:true,nativeFunctionalRetirementVerified:true,batch71AcceptanceVerified:false,probeCompleted:true,translatedArm64InstancePixelSemanticsVerified:true,instrumentationResultCode:-1,outcome:"arm64_app_native_instance_pixel_semantics_via_translation_verified"});
 for(const k of ["nativeInstanceDivisorVerified","nativeInstancedAndZeroDrawVerified","nativeInstanceRetirementVerified","translatedArm64NativeInstanceVerified","divisorComparisonDiagnosticEnabled","failureStage"])delete a[k];
 a.publicSdkInventory.availableGiBAtStart=83;
 Object.assign(a.packageIdentity,{librarySha256:"7ac70911603c1b30d01d4d7e5a488b48b1a77129c34082482f349b02e8b30bd6",apkSha256:"68219421a6a4375aca1500519ae13767015f0fb77caf035b20d6f493ff0f69ce"});
 Object.assign(a.instrumentationStatus,{completionCodeCategory:"success",checkpointCount:45,lastCheckpoint:44,lastNativePhase:41});
 const colors=[[255,0,0,255],[0,255,0,255],[0,0,255,255],[255,255,255,255]];
 const pixels=epoch=>Array.from({length:256},(_,i)=>{const x=Math.floor(i/4)%8,y=Math.floor(i/32),q=(x>=4?1:0)+(y>=4?2:0),k=i%4;return epoch===2?(k===3?255:0):colors[epoch===1?q:Math.floor(q/2)][k]});
 const hash=b=>b.reduce((h,x)=>Math.imul(h^x,16777619)>>>0,2166136261);
 const hashes=[0,1,2,3].map(i=>hash(pixels(i)));
 const changed=pixels(0).filter((v,i)=>v!==pixels(1)[i]).length,returnIdentical=pixels(0).filter((v,i)=>v===pixels(3)[i]).length;
 const queryExpected=[0,0,0,0,1,2,0,1,2,0,1,1,0,1,1,0,1,2];
 const observedQueries=Array(18).fill(0);
 const queryMatches=queryExpected.filter((v,i)=>v===observedQueries[i]).length;
 equal(sites.queryCategories,{1:"sentinel_minus_one",2:"zero",3:"one",4:"two",5:"other"},"query category map");
 equal(sites.queryExpectedCategories,queryExpected.map(x=>x+2),"source expected query sequence");
 assert(sites.checks.length===54&&sites.nativeCheckpointOffset===3&&sites.checks.every((s,i)=>s.id===i+1),"site map sequence");
 const native={machine:183,pointerBytes:8,uidMatches:1,pidMatches:1,tidMatches:1,displayInitialized:1,apiBound:1,rgbaPbufferConfigVerified:1,pbufferCreated:1,pbufferDimensionsVerified:1,contextCreated:1,clientVersionAdmitted:1,currentBindingVerified:1,glMajorAdmitted:1,compiledShaders:2,linkedProgram:1,targetTextureCreated:1,framebufferComplete:1,vertexArrayCreated:1,initialNonDivisorAttributeStateVerified:1,vertexBuffersCreated:3,positionBytesUploaded:32,instanceOffsetBytesUploaded:32,instanceColorBytesUploaded:64,attributeSetups:3,initialDivisorSetups:3,divisorChanges:2,nonDivisorAttributeCaptureChecks:12,globalArrayBufferZeroChecks:4,requestedDivisor2Draws:2,requestedDivisor1Draws:1,zeroInstanceDraws:1,instancedDrawCommands:4,instancesRequested:12,readbacks:4,firstMatches:256,firstHash:hashes[0],secondMatches:256,secondHash:hashes[1],zeroMatches:256,zeroHash:hashes[2],returnMatches:256,returnHash:hashes[3],totalByteComparisons:1024,divisorChangeChangedBytes:changed,divisorChangeUnchangedBytes:256-changed,returnBytesIdentical:returnIdentical,glObjectsDeleted:9,glErrorsAbsent:1,bindingReleased:1,contextDestroyed:1,surfaceDestroyed:1,displayTerminated:1,callerRetained:1,divisorQueries:18,divisorQueryMatches:queryMatches,...Object.fromEntries(observedQueries.map((v,i)=>["divisorQueryCategory"+i,v+2])),eventCount:41};
 a.application={outcome:"pass",identityVerified:true,libraryLoaded:true,javaCallerRetained:true,native,trace:Array.from({length:41},(_,i)=>i+1),lastCompletedPhase:41,nativeDiagnostic:null};
 Object.assign(expected.oracleSelfTest,{negativeControlsRejected:278,independentQueryAndPixelOraclesVerified:true,pixelMismatchNotPromoted:true});
 delete expected.oracleSelfTest.boundedDivisorComparisonVerified;
 delete expected.oracleSelfTest.javaComparisonCannotOverrideNativeFailure;
 equal(r,expected,"record");
 assert(Object.keys(native).length===75&&changed===96&&returnIdentical===256&&queryMatches===8&&hashes[0]===hashes[3],"independent oracle accounting");
 assert(r.aggregate.application.native.divisorQueryMatches===8&&!r.aggregate.nativeDivisorQueriesMatchRequests&&r.aggregate.nativeInstancedPixelSemanticsVerified&&r.aggregate.nativeZeroInstancePixelsVerified&&r.aggregate.nativeFunctionalRetirementVerified&&!r.aggregate.batch71AcceptanceVerified,"query and render acceptance separated");
 assert(r.aggregate.instrumentationStatus.checkpointCount===45&&r.aggregate.instrumentationStatus.lastNativePhase===41&&r.aggregate.application.trace.length===41&&r.aggregate.instrumentationResultCode===-1,"completion");
 return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,checkpointCount:45,nativeEvents:41,divisorQueries:18,divisorQueriesMatched:queryMatches,divisorQueriesMismatched:18-queryMatches,allQueriesReturnedZero:true,allRequestedNonzeroQueriesMismatched:true,nativeDivisorQueriesMatchRequests:false,instancedDrawCommands:4,instancesRequested:12,exactPixelBytes:1024,epochHashes:hashes,changedBytes:changed,returnBytesIdentical:returnIdentical,zeroInstancePixelsVerified:true,glObjectsDeleted:9,retirementVerified:true,translatedArm64InstancePixelSemanticsVerified:true,batch71AcceptanceVerified:false,rootCauseEstablished:false,nativeArm64RuntimeVerified:false,physicalGpuVerified:false,gameInstancePathTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppInstancePixelsArchiveNegatives(r,prior,sites){
 let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x));const at=(x,path)=>path.reduce((v,k)=>v[k],x);
 const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyArmAppInstancePixelsArchive(copy,prior,sites)}catch(e){err=e}if(!err?.message.startsWith("ARM APP INSTANCE PIXELS: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
 const walk=(v,path)=>{
  if(v===null||typeof v!=="object")return;
  if(Array.isArray(v)){trial(path,a=>a.push(null));for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}}
  else{trial(path,a=>a.unexpectedRawField=1);for(const k of Object.keys(v))trial(path,a=>delete a[k]);}
  for(const [k,x] of Object.entries(v)){if(x!==null&&typeof x==="object")walk(x,[...path,k]);else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});}
 };walk(r,[]);
 trial(["aggregate","application","native"],a=>{a.divisorQueryMatches=18;[0,0,0,0,1,2,0,1,2,0,1,1,0,1,1,0,1,2].forEach((v,i)=>a["divisorQueryCategory"+i]=v+2)});
 trial(["aggregate"],a=>{a.batch71AcceptanceVerified=true;a.nativeDivisorQueriesMatchRequests=true});
 trial(["aggregate","application","native"],a=>{a.firstMatches=255;a.firstHash=123;a.returnBytesIdentical=255});
 trial(["aggregate","application","native"],a=>a.rawPixels=[255,0,0,255]);
 for(const change of [s=>s.queryCategories[2]="one",s=>s.queryExpectedCategories[4]=2,s=>s.nativeCheckpointOffset=2,s=>s.checks.pop()]){
  const bad=clone(sites);change(bad);let err;try{verifyArmAppInstancePixelsArchive(r,prior,bad)}catch(e){err=e}
  if(!err?.message.startsWith("ARM APP INSTANCE PIXELS: "))throw Error("site mapping mutation accepted");rejected++;
 }
 return rejected;
}

const armAppInstancePixelsRecord=JSON.parse(readFileSync(new URL("./evidence/47646463588.json",import.meta.url),"utf8"));
const armAppInstancePixelsSites=JSON.parse(readFileSync(new URL("./evidence/batch72-diagnostic-sites.json",import.meta.url),"utf8"));
const armAppInstancePixelsArchive=verifyArmAppInstancePixelsArchive(armAppInstancePixelsRecord,armAppInstanceDivisorComparisonRecord,armAppInstancePixelsSites);
const armAppInstancePixelsNegatives=checkArmAppInstancePixelsArchiveNegatives(armAppInstancePixelsRecord,armAppInstanceDivisorComparisonRecord,armAppInstancePixelsSites);
// Batch 73: exact integer transform feedback in two guarded ranges.
function verifyArmAppFeedbackArchive(r,prior,sites){
 const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP FEEDBACK: "+msg)};
 const equal=(x,y,p)=>{
  if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
  assert(Array.isArray(x)===Array.isArray(y),p);
  const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
  for(const k of yk)equal(x[k],y[k],p+"."+k);
 };
 const clone=x=>JSON.parse(JSON.stringify(x));
 const sourceRevision="244db0b309d127918d285b4df255bd4991a660d1",run=47649516823;
 assert(prior.run===47646463588&&prior.aggregate.translatedArm64InstancePixelSemanticsVerified&&!prior.aggregate.batch71AcceptanceVerified,"prior pixel evidence only");
 const expected=clone(prior),a=expected.aggregate;
 Object.assign(expected,{run,job:146082114944,sourceRevision});
 Object.assign(a,{run:String(run),sourceRevision,evidenceKind:"owned_single_x86_64_app_translated_arm64_transform_feedback",nativeTransformFeedbackReflectionVerified:true,nativeTransformFeedbackRangesVerified:true,nativeTransformFeedbackPrimitiveCountsVerified:true,nativeTransformFeedbackMappedBytesVerified:true,nativeTransformFeedbackRetirementVerified:true,translatedArm64TransformFeedbackVerified:true,feedbackPauseResumeVerified:false,separateFeedbackAttribsVerified:false,feedbackPerformanceVerified:false,gameFeedbackPathTested:false,rawFeedbackBytesRetained:false,outcome:"arm64_app_native_transform_feedback_two_guarded_ranges_via_translation_verified"});
 for(const k of ["nativeDivisorQueriesMatchRequests","functionalInstanceObservationComplete","nativeInstancedPixelSemanticsVerified","nativeZeroInstancePixelsVerified","nativeFunctionalRetirementVerified","batch71AcceptanceVerified","translatedArm64InstancePixelSemanticsVerified","indexedInstancingVerified","indirectInstancingVerified","instancePerformanceVerified","gameInstancePathTested","rawPixelBytesRetained"])delete a[k];
 a.publicSdkInventory.availableGiBAtStart=87;
 Object.assign(a.packageIdentity,{librarySha256:"252a85447ed519ef8346888bf61ed16cc51bf5caaeaf74c30d83fe9990976a0a",apkSha256:"af6d8a9d9f305828c96498f2e8ec7c5b6e7f90a2d23637d25d783e36c649b414"});
 Object.assign(a.instrumentationStatus,{checkpointCount:38,lastCheckpoint:37,lastNativePhase:34});
 const bufferBytes=176,offsets=[16,96],captureBytes=64,biases=[10,30],points=4;
 const bytes=new Uint8Array(bufferBytes).fill(165),view=new DataView(bytes.buffer),hashes=[];
 const hash=b=>b.reduce((h,x)=>Math.imul(h^x,16777619)>>>0,2166136261);
 const guard=bufferBytes-2*captureBytes;
 for(let e=0;e<2;e++){
  const bias=biases[e];
  for(let i=0;i<points;i++){
   const tuple=[bias+i,bias-2*i,3*i+1,-bias-i];
   tuple.forEach((v,k)=>view.setInt32(offsets[e]+i*16+k*4,v,true));
  }
  hashes.push(hash(bytes));
 }
 assert(hashes[0]!==hashes[1]&&guard===48&&offsets[0]+captureBytes<offsets[1]&&offsets[1]+captureBytes<bufferBytes,"independent bounded layout");
 equal({schema:sites.schema,nativeCheckpointOffset:sites.nativeCheckpointOffset,expectedTraceLength:sites.expectedTraceLength,epochBiases:sites.epochBiases,offsets:sites.offsets,bufferBytes:sites.bufferBytes,captureBytes:sites.captureBytes},{schema:1,nativeCheckpointOffset:3,expectedTraceLength:34,epochBiases:biases,offsets,bufferBytes,captureBytes},"source layout");
 assert(sites.checks.length===64&&sites.checks.every((s,i)=>s.id===i+1&&typeof s.expression==="string"&&s.expression.length>0),"source site sequence");
 const native={machine:183,pointerBytes:8,uidMatches:1,pidMatches:1,tidMatches:1,displayInitialized:1,apiBound:1,rgbaPbufferConfigVerified:1,pbufferCreated:1,pbufferDimensionsVerified:1,contextCreated:1,clientVersionAdmitted:1,currentBindingVerified:1,glMajorAdmitted:1,compiledShaders:2,linkedProgram:1,reflectedVaryings:1,interleavedIntVec4Verified:1,uniformLocated:1,vertexArrayCreated:1,defaultFramebufferVerified:1,feedbackLimitsAdmitted:1,feedbackObjectCreated:1,feedbackInitiallyInactive:1,outputBufferCreated:1,outputBytesInitialized:bufferBytes,rasterizerDiscardEnabled:1,queryNameGenerated:1,rangeBindingsVerified:2,uniformValuesVerified:2,beginQueries:2,beginFeedback:2,activeFeedbackChecks:2,pointDraws:2,verticesRequested:points*2,endFeedback:2,endQueries:2,inactiveFeedbackChecks:2,primitiveQueriesRead:2,firstPrimitivesWritten:points,secondPrimitivesWritten:points,indexedBindingsCleared:2,maps:2,unmaps:2,firstMatches:bufferBytes,firstHash:hashes[0],secondMatches:bufferBytes,secondHash:hashes[1],firstCapturedBytesMatched:captureBytes,secondCapturedBytesMatched:captureBytes,firstFutureBytesUntouched:captureBytes,firstGuardBytesMatched:guard,secondGuardBytesMatched:guard,retainedFirstBytesMatched:captureBytes,totalByteComparisons:bufferBytes*2,rasterizerDiscardDisabled:1,bindingsCleared:1,glObjectsDeleted:7,glErrorsAbsent:1,bindingReleased:1,contextDestroyed:1,surfaceDestroyed:1,displayTerminated:1,callerRetained:1,eventCount:34};
 a.application={outcome:"pass",identityVerified:true,libraryLoaded:true,javaCallerRetained:true,native,trace:Array.from({length:34},(_,i)=>i+1),lastCompletedPhase:34,nativeDiagnostic:null};
 for(const k of ["es3FramebufferAndProgramRequired","independentQueryAndPixelOraclesVerified","pixelMismatchNotPromoted","divisorTransitionsAndExactFourReadbacksRequired","instanceBufferAndContextRetirementRequired"])delete expected.oracleSelfTest[k];
 Object.assign(expected.oracleSelfTest,{negativeControlsRejected:227,reflectedInterleavedIntegerVaryingRequired:true,twoGuardedFeedbackRangesAndPrimitiveCountsRequired:true,independentExactMappedByteOracleVerified:true,feedbackBufferQueryAndContextRetirementRequired:true});
 equal(r,expected,"record");
 assert(Object.keys(native).length===65&&native.firstCapturedBytesMatched+native.firstFutureBytesUntouched+native.firstGuardBytesMatched===bufferBytes&&native.secondCapturedBytesMatched+native.retainedFirstBytesMatched+native.secondGuardBytesMatched===bufferBytes,"independent byte accounting");
 assert(r.aggregate.instrumentationStatus.checkpointCount===38&&r.aggregate.instrumentationStatus.lastNativePhase===34&&r.aggregate.application.trace.length===34&&r.aggregate.instrumentationResultCode===-1,"complete checkpoint and native report");
 return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,checkpointCount:38,nativeEvents:34,reflectedInterleavedIntegerVaryings:1,outputBufferBytes:bufferBytes,captureOffsets:offsets,captureBytesPerEpoch:captureBytes,feedbackCaptures:2,verticesRequested:8,primitivesReportedWritten:8,exactMappedBytes:bufferBytes*2,guardBytesMatched:guard*2,firstFutureBytesUntouched:captureBytes,retainedFirstBytesMatched:captureBytes,epochHashes:hashes,maps:2,unmaps:2,glObjectsDeleted:7,retirementVerified:true,translatedArm64TransformFeedbackVerified:true,feedbackPauseResumeVerified:false,separateFeedbackAttribsVerified:false,nativeArm64RuntimeVerified:false,physicalGpuVerified:false,gameFeedbackPathTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppFeedbackArchiveNegatives(r,prior,sites){
 let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x));const at=(x,path)=>path.reduce((v,k)=>v[k],x);
 const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyArmAppFeedbackArchive(copy,prior,sites)}catch(e){err=e}if(!err?.message.startsWith("ARM APP FEEDBACK: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
 const walk=(v,path)=>{
  if(v===null||typeof v!=="object")return;
  if(Array.isArray(v)){trial(path,a=>a.push(null));for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}}
  else{trial(path,a=>a.unexpectedRawField=1);for(const k of Object.keys(v))trial(path,a=>delete a[k]);}
  for(const [k,x] of Object.entries(v)){if(x!==null&&typeof x==="object")walk(x,[...path,k]);else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});}
 };walk(r,[]);
 trial(["aggregate","application","native"],a=>{a.firstPrimitivesWritten=3;a.secondPrimitivesWritten=5;});
 trial(["aggregate","application","native"],a=>{a.firstGuardBytesMatched=47;a.firstCapturedBytesMatched=65;});
 trial(["aggregate","application","native"],a=>a.rawCaptureBytes=[165,0,0,0]);
 trial(["aggregate"],a=>{a.feedbackPauseResumeVerified=true;a.separateFeedbackAttribsVerified=true;});
 for(const change of [s=>s.offsets[1]=80,s=>s.epochBiases[1]=31,s=>s.bufferBytes=175,s=>s.captureBytes=60,s=>s.nativeCheckpointOffset=2,s=>s.checks.pop()]){
  const bad=clone(sites);change(bad);let err;try{verifyArmAppFeedbackArchive(r,prior,bad)}catch(e){err=e}
  if(!err?.message.startsWith("ARM APP FEEDBACK: "))throw Error("site mapping mutation accepted");rejected++;
 }
 return rejected;
}

const armAppFeedbackRecord=JSON.parse(readFileSync(new URL("./evidence/47649516823.json",import.meta.url),"utf8"));
const armAppFeedbackSites=JSON.parse(readFileSync(new URL("./evidence/batch73-diagnostic-sites.json",import.meta.url),"utf8"));
const armAppFeedbackArchive=verifyArmAppFeedbackArchive(armAppFeedbackRecord,armAppInstancePixelsRecord,armAppFeedbackSites);
const armAppFeedbackNegatives=checkArmAppFeedbackArchiveNegatives(armAppFeedbackRecord,armAppInstancePixelsRecord,armAppFeedbackSites);
// Batch 74: exact four-sample RGBA8 framebuffer resolve and retained destination.
function verifyArmAppResolveArchive(r,prior,sites){
 const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP RESOLVE: "+msg)};
 const equal=(x,y,p)=>{
  if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
  assert(Array.isArray(x)===Array.isArray(y),p);
  const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
  for(const k of yk)equal(x[k],y[k],p+"."+k);
 };
 const clone=x=>JSON.parse(JSON.stringify(x));
 const sourceRevision="949f2a7fcf11454517dca14e86f8b443a21785a7",run=47651281930;
 assert(prior.run===47649516823&&prior.aggregate.translatedArm64TransformFeedbackVerified&&!prior.aggregate.nativeArm64Verified,"prior translated feedback evidence only");
 const expected=clone(prior),a=expected.aggregate;
 Object.assign(expected,{run,job:146087677088,sourceRevision});
 Object.assign(a,{run:String(run),sourceRevision,evidenceKind:"owned_single_x86_64_app_translated_arm64_msaa_resolve",nativeRgba8FourSampleAdmissionVerified:true,nativeDistinctResolveBindingsVerified:true,nativeMultisampleResolveVerified:true,nativeResolvedPixelBytesVerified:true,nativeResolveRetirementVerified:true,translatedArm64MsaaResolveVerified:true,perSampleCoverageVerified:false,depthStencilResolveVerified:false,resolvePerformanceVerified:false,gameResolvePathTested:false,rawPixelBytesRetained:false,outcome:"arm64_app_native_msaa_resolve_exact_pixels_via_translation_verified"});
 for(const k of ["nativeTransformFeedbackReflectionVerified","nativeTransformFeedbackRangesVerified","nativeTransformFeedbackPrimitiveCountsVerified","nativeTransformFeedbackMappedBytesVerified","nativeTransformFeedbackRetirementVerified","translatedArm64TransformFeedbackVerified","feedbackPauseResumeVerified","separateFeedbackAttribsVerified","feedbackPerformanceVerified","gameFeedbackPathTested","rawFeedbackBytesRetained"])delete a[k];
 Object.assign(a.packageIdentity,{librarySha256:"ebe6aabd49cc54c5529e94af3e61daa4993b7003eb6abb4ce195a14dabb857a5",apkSha256:"e3f857f996ca25c1cf4825d1fdedf0c2ccc0c636b53902bd26fc46bce3c9da8a"});
 Object.assign(a.instrumentationStatus,{checkpointCount:31,lastCheckpoint:30,lastNativePhase:27});
 const side=8,pixelBytes=side*side*4;
 const pixels=epoch=>Array.from({length:pixelBytes},(_,i)=>{const x=Math.floor(i/4)%side,y=Math.floor(i/(side*4)),k=i%4;return (epoch===0?[0,0,0,255]:epoch===1?(x<4?[255,0,0,255]:[0,255,0,255]):(y<4?[0,0,255,255]:[255,255,255,255]))[k];});
 const hash=b=>b.reduce((h,x)=>Math.imul(h^x,16777619)>>>0,2166136261);
 const hashes=[0,1,1,2].map(e=>hash(pixels(e))),changed=pixels(1).filter((v,i)=>v!==pixels(2)[i]).length;
 assert(new Set(hashes).size===3&&changed===128,"independent spatial palettes");
 equal({schema:sites.schema,nativeCheckpointOffset:sites.nativeCheckpointOffset,expectedTraceLength:sites.expectedTraceLength,side:sites.side,requestedSamples:sites.requestedSamples,readbackEpochs:sites.readbackEpochs},{schema:1,nativeCheckpointOffset:3,expectedTraceLength:27,side:8,requestedSamples:4,readbackEpochs:["black_baseline","red_left_green_right_resolve","retained_first_after_source_change","blue_lower_white_upper_resolve"]},"source layout");
 assert(sites.checks.length===50&&sites.checks.every((s,i)=>s.id===i+1&&typeof s.expression==="string"&&s.expression.length>0),"source site sequence");
 const native={machine:183,pointerBytes:8,uidMatches:1,pidMatches:1,tidMatches:1,displayInitialized:1,apiBound:1,rgbaPbufferConfigVerified:1,pbufferCreated:1,pbufferDimensionsVerified:1,contextCreated:1,clientVersionAdmitted:1,currentBindingVerified:1,glMajorAdmitted:1,rgba8FourSamplesAdvertised:1,requestedSamples:4,sourceSamples:4,destinationSamples:0,renderbuffersCreated:2,renderbufferFormatsVerified:2,renderbufferDimensionsVerified:2,framebuffersCreated:2,attachmentIdentitiesVerified:2,framebufferSampleStatesVerified:2,sourceSampleBuffers:1,destinationSampleBuffers:0,completeTargetChecks:9,destinationBaselineClears:1,sourceColorClears:4,sourceEpochs:2,resolveCommands:2,distinctResolveBindingChecks:2,readbacks:4,baselineMatches:pixelBytes,baselineHash:hashes[0],firstMatches:pixelBytes,firstHash:hashes[1],retainedMatches:pixelBytes,retainedHash:hashes[2],secondMatches:pixelBytes,secondHash:hashes[3],retainedBytesIdentical:pixelBytes,changedBytes:changed,unchangedBytes:pixelBytes-changed,totalByteComparisons:pixelBytes*4,bindingsCleared:1,glObjectsDeleted:4,glErrorsAbsent:1,bindingReleased:1,contextDestroyed:1,surfaceDestroyed:1,displayTerminated:1,callerRetained:1,eventCount:27};
 a.application={outcome:"pass",identityVerified:true,libraryLoaded:true,javaCallerRetained:true,native,trace:Array.from({length:27},(_,i)=>i+1),lastCompletedPhase:27,nativeDiagnostic:null};
 for(const k of ["reflectedInterleavedIntegerVaryingRequired","twoGuardedFeedbackRangesAndPrimitiveCountsRequired","independentExactMappedByteOracleVerified","feedbackBufferQueryAndContextRetirementRequired"])delete expected.oracleSelfTest[k];
 Object.assign(expected.oracleSelfTest,{negativeControlsRejected:191,rgba8FourSampleAdmissionRequired:true,distinctReadDrawAndSingleSampleTargetRequired:true,independentExactResolvedPixelOracleVerified:true,resolveFramebufferRenderbufferAndContextRetirementRequired:true});
 equal(r,expected,"record");
 assert(Object.keys(native).length===54&&native.sourceSamples===4&&native.destinationSamples===0&&native.changedBytes+native.unchangedBytes===pixelBytes&&native.firstHash===native.retainedHash,"independent sample and byte accounting");
 assert(r.aggregate.instrumentationStatus.checkpointCount===31&&r.aggregate.instrumentationStatus.lastNativePhase===27&&r.aggregate.application.trace.length===27&&r.aggregate.instrumentationResultCode===-1,"complete checkpoint and native report");
 return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,checkpointCount:31,nativeEvents:27,requestedSamples:4,sourceSamples:4,destinationSamples:0,renderbuffersCreated:2,framebuffersCreated:2,completeTargetChecks:9,resolveCommands:2,readbacks:4,exactPixelBytes:pixelBytes*4,retainedBytesIdentical:pixelBytes,changedBytes:changed,epochHashes:hashes,glObjectsDeleted:4,retirementVerified:true,translatedArm64MsaaResolveVerified:true,perSampleCoverageVerified:false,depthStencilResolveVerified:false,nativeArm64RuntimeVerified:false,physicalGpuVerified:false,gameResolvePathTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppResolveArchiveNegatives(r,prior,sites){
 let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x));const at=(x,path)=>path.reduce((v,k)=>v[k],x);
 const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyArmAppResolveArchive(copy,prior,sites)}catch(e){err=e}if(!err?.message.startsWith("ARM APP RESOLVE: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
 const walk=(v,path)=>{
  if(v===null||typeof v!=="object")return;
  if(Array.isArray(v)){trial(path,a=>a.push(null));for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}}
  else{trial(path,a=>a.unexpectedRawField=1);for(const k of Object.keys(v))trial(path,a=>delete a[k]);}
  for(const [k,x] of Object.entries(v)){if(x!==null&&typeof x==="object")walk(x,[...path,k]);else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});}
 };walk(r,[]);
 trial(["aggregate","application","native"],a=>{a.requestedSamples=2;a.sourceSamples=2;});
 trial(["aggregate","application","native"],a=>{a.changedBytes=127;a.unchangedBytes=129;});
 trial(["aggregate","application","native"],a=>{a.retainedHash=a.secondHash;a.retainedBytesIdentical=0;});
 trial(["aggregate","application","native"],a=>a.rawPixels=[255,0,0,255]);
 trial(["aggregate"],a=>{a.perSampleCoverageVerified=true;a.depthStencilResolveVerified=true;});
 for(const change of [s=>s.requestedSamples=2,s=>s.side=4,s=>s.readbackEpochs.reverse(),s=>s.nativeCheckpointOffset=2,s=>s.checks.pop()]){
  const bad=clone(sites);change(bad);let err;try{verifyArmAppResolveArchive(r,prior,bad)}catch(e){err=e}
  if(!err?.message.startsWith("ARM APP RESOLVE: "))throw Error("site mapping mutation accepted");rejected++;
 }
 return rejected;
}

const armAppResolveRecord=JSON.parse(readFileSync(new URL("./evidence/47651281930.json",import.meta.url),"utf8"));
const armAppResolveSites=JSON.parse(readFileSync(new URL("./evidence/batch74-diagnostic-sites.json",import.meta.url),"utf8"));
const armAppResolveArchive=verifyArmAppResolveArchive(armAppResolveRecord,armAppFeedbackRecord,armAppResolveSites);
const armAppResolveNegatives=checkArmAppResolveArchiveNegatives(armAppResolveRecord,armAppFeedbackRecord,armAppResolveSites);
// Batch 75: bounded incomplete layer1 readback; no full texture-array acceptance.
function verifyArmAppTextureLayersIncompleteArchive(r,prior,sites){
 const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP TEXTURE LAYERS INCOMPLETE: "+msg)};
 const equal=(x,y,p)=>{
  if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
  assert(Array.isArray(x)===Array.isArray(y),p);
  const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
  for(const k of yk)equal(x[k],y[k],p+"."+k);
 };
 const clone=x=>JSON.parse(JSON.stringify(x));
 const sourceRevision="07f09cadac67a578fcaad38cf858de5f92921b5e",run=47653172910;
 assert(prior.run===47651281930&&prior.aggregate.translatedArm64MsaaResolveVerified&&!prior.aggregate.nativeArm64Verified,"prior resolve evidence only");
 const expected=clone(prior),a=expected.aggregate;
 Object.assign(expected,{run,job:146093567028,sourceRevision});
 Object.assign(a,{run:String(run),sourceRevision,evidenceKind:"owned_single_x86_64_app_translated_arm64_texture_layers",nativeEs3PbufferContextVerified:false,nativeArrayLayerStorageVerified:false,nativeLayerAttachmentSwitchingVerified:false,nativeSelectiveLayerUpdateVerified:false,nativeArraySamplerPixelsVerified:false,nativeTextureLayerRetirementVerified:false,translatedArm64TextureLayersVerified:false,arrayMipmappingVerified:false,arrayFilteringVerified:false,textureLayerPerformanceVerified:false,gameTextureLayerPathTested:false,probeCompleted:false,instrumentationResultCode:0,failureStage:"native_texture_layers_instrumentation",outcome:"native_texture_layers_oracle_failed"});
 for(const k of ["nativeRgba8FourSampleAdmissionVerified","nativeDistinctResolveBindingsVerified","nativeMultisampleResolveVerified","nativeResolvedPixelBytesVerified","nativeResolveRetirementVerified","translatedArm64MsaaResolveVerified","perSampleCoverageVerified","depthStencilResolveVerified","resolvePerformanceVerified","gameResolvePathTested"])delete a[k];
 a.publicSdkInventory.availableGiBAtStart=83;
 Object.assign(a.packageIdentity,{librarySha256:"840a4b212fcc54f7678faa81ebe49ba01a304e4f2d49e7ffa5a6f86f35acc202",apkSha256:"da79781ffbe71cd7c91c52e6af563261a4198ebea22b7087e91fef552180e253"});
 Object.assign(a.instrumentationStatus,{completionCodeCategory:"canceled",checkpointCount:18,lastCheckpoint:17,lastNativePhase:14});
 equal({schema:sites.schema,nativeCheckpointOffset:sites.nativeCheckpointOffset,expectedTraceLength:sites.expectedTraceLength,side:sites.side,layers:sites.layers,patchLayer:sites.patchLayer,patchRect:sites.patchRect,readbackEpochs:sites.readbackEpochs},{schema:1,nativeCheckpointOffset:3,expectedTraceLength:32,side:8,layers:2,patchLayer:1,patchRect:[4,0,4,8],readbackEpochs:["layer0_initial","layer1_initial","layer1_patched","layer0_retained","sample_layer0","sample_layer1_patched","sample_layer0_return"]},"source layout");
 assert(sites.checks.length===55&&sites.checks.every((s,i)=>s.id===i+1&&typeof s.expression==="string"&&s.expression.length>0),"source site sequence");
 equal(sites.checks[11],{id:12,expression:"out[i]==expected[i]"},"failed readback comparison site");
 a.application={outcome:"incomplete",identityVerified:true,libraryLoaded:true,javaCallerRetained:true,native:{},trace:[],lastCompletedPhase:14,nativeDiagnostic:{lastCompletedPhase:14,failedCheck:12}};
 for(const k of ["rgba8FourSampleAdmissionRequired","distinctReadDrawAndSingleSampleTargetRequired","independentExactResolvedPixelOracleVerified","resolveFramebufferRenderbufferAndContextRetirementRequired"])delete expected.oracleSelfTest[k];
 Object.assign(expected.oracleSelfTest,{negativeControlsRejected:227,arrayStorageAndUploadAdmissionRequired:true,layerAttachmentAndSelectiveUpdateRequired:true,independentExactLayerAndSamplerOracleVerified:true,textureLayerFramebufferProgramAndContextRetirementRequired:true});
 equal(r,expected,"record");
 assert(r.aggregate.instrumentationStatus.lastCheckpoint===14+sites.nativeCheckpointOffset&&r.aggregate.instrumentationStatus.checkpointCount===18&&r.aggregate.application.nativeDiagnostic.lastCompletedPhase===14&&r.aggregate.application.nativeDiagnostic.failedCheck===12&&r.aggregate.checkpointReportConsistent,"bounded canceled checkpoint and diagnostic");
 return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,checkpointCount:18,lastNativePhase:14,failedCheck:12,failedReadbackEpoch:"layer1_initial",firstLayerComparisonCompletedCheckpoint:true,secondLayerAttachmentCompletedCheckpoint:true,secondLayerReadbackExact:false,readCommandGlErrorGuardPassedBeforeMismatch:true,observedMismatchValueRetained:false,fullNativeCountersRetained:false,selectiveLayerUpdateReached:false,samplerDrawReached:false,retirementVerified:false,translatedArm64TextureLayersVerified:false,rootCauseEstablished:false,nativeArm64RuntimeVerified:false,physicalGpuVerified:false,gameTextureLayerPathTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppTextureLayersIncompleteArchiveNegatives(r,prior,sites){
 let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x));const at=(x,path)=>path.reduce((v,k)=>v[k],x);
 const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyArmAppTextureLayersIncompleteArchive(copy,prior,sites)}catch(e){err=e}if(!err?.message.startsWith("ARM APP TEXTURE LAYERS INCOMPLETE: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
 const walk=(v,path)=>{
  if(v===null||typeof v!=="object")return;
  if(Array.isArray(v)){trial(path,a=>a.push(null));for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}}
  else{trial(path,a=>a.unexpectedRawField=1);for(const k of Object.keys(v))trial(path,a=>delete a[k]);}
  for(const [k,x] of Object.entries(v)){if(x!==null&&typeof x==="object")walk(x,[...path,k]);else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});}
 };walk(r,[]);
 trial(["aggregate","application"],a=>{a.native={firstLayerMatches:256,secondLayerMatches:255};});
 trial(["aggregate","application","nativeDiagnostic"],a=>a.rawMismatchByte=0);
 trial(["aggregate"],a=>{a.nativeArrayLayerStorageVerified=true;a.nativeLayerAttachmentSwitchingVerified=true;});
 trial(["aggregate"],a=>{a.probeCompleted=true;a.translatedArm64TextureLayersVerified=true;});
 for(const change of [s=>s.patchLayer=0,s=>s.patchRect[0]=0,s=>s.readbackEpochs.reverse(),s=>s.nativeCheckpointOffset=2,s=>s.checks[11].expression="out[i]!=expected[i]",s=>s.checks.pop()]){
  const bad=clone(sites);change(bad);let err;try{verifyArmAppTextureLayersIncompleteArchive(r,prior,bad)}catch(e){err=e}
  if(!err?.message.startsWith("ARM APP TEXTURE LAYERS INCOMPLETE: "))throw Error("site mapping mutation accepted");rejected++;
 }
 return rejected;
}

const armAppTextureLayersRecord=JSON.parse(readFileSync(new URL("./evidence/47653172910.json",import.meta.url),"utf8"));
const armAppTextureLayersSites=JSON.parse(readFileSync(new URL("./evidence/batch75-diagnostic-sites.json",import.meta.url),"utf8"));
const armAppTextureLayersIncompleteArchive=verifyArmAppTextureLayersIncompleteArchive(armAppTextureLayersRecord,armAppResolveRecord,armAppTextureLayersSites);
const armAppTextureLayersIncompleteNegatives=checkArmAppTextureLayersIncompleteArchiveNegatives(armAppTextureLayersRecord,armAppResolveRecord,armAppTextureLayersSites);
// Batch 76: completed diagnostic with observed pixel mismatch; Batch75 remains failed.
function verifyArmAppTextureLayersDiagnosticArchive(r,prior,sites,priorSites){
 const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP TEXTURE LAYERS DIAGNOSTIC: "+msg)};
 const equal=(x,y,p)=>{
  if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
  assert(Array.isArray(x)===Array.isArray(y),p);
  const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
  for(const k of yk)equal(x[k],y[k],p+"."+k);
 };
 const clone=x=>JSON.parse(JSON.stringify(x)),run=47656341281,sourceRevision="abc526d50fb0ff4d9b2150903b315863ee6452fb";
 assert(prior.run===47653172910&&prior.aggregate.probeCompleted===false&&prior.aggregate.translatedArm64TextureLayersVerified===false&&prior.aggregate.application.nativeDiagnostic.failedCheck===12,"Batch75 failure preserved");
 const expectedSites=clone(priorSites);
 expectedSites.description="Batch76 bounded diagnostic assertion sites; Batch75 map unchanged";
 for(const [id,expression] of [[12,"readIndex>=0&&readIndex<7&&epoch>=0&&epoch<3"],[43,"s.v[F_RETAINED_LAYER_BYTES_IDENTICAL]<=256"],[44,"s.v[F_PATCH_LEFT_BYTES_IDENTICAL]<=128"],[45,"s.v[F_SAMPLE_FIRST_DIRECT_MATCHES]<=256&&s.v[F_SAMPLE_PATCHED_DIRECT_MATCHES]<=256&&s.v[F_SAMPLE_RETURN_DIRECT_MATCHES]<=256"],[46,"s.v[F_PATCH_CHANGED_BYTES]+s.v[F_PATCH_UNCHANGED_BYTES]==256&&s.v[F_TOTAL_BYTE_COMPARISONS]==1792"]])expectedSites.checks[id-1].expression=expression;
 equal(sites,expectedSites,"source map");
 const expected=clone(prior),a=expected.aggregate;
 Object.assign(expected,{run,job:146103522982,sourceRevision});
 Object.assign(a,{run:String(run),sourceRevision,evidenceKind:"owned_single_x86_64_app_translated_arm64_texture_layers_diagnostic",nativeEs3PbufferContextVerified:true,nativeArrayLayerStorageVerified:true,nativeLayerAttachmentSwitchingVerified:true,nativeTextureLayerRetirementVerified:true,probeCompleted:true,diagnosticCompleted:true,batch76ExactPixelOraclePassed:false,batch75AcceptanceRemainsFalse:true,allOperationGuardsCompleted:true,batch76ExactTextureLayersVerified:false,instrumentationResultCode:-1,outcome:"texture_layer_diagnostic_completed_pixel_mismatch"});
 delete a.translatedArm64TextureLayersVerified;delete a.failureStage;
 Object.assign(a.packageIdentity,{librarySha256:"7865fe03b2049495c300770245d07c6f91ec403a8c0efea55c6acdcd65c65898",apkSha256:"e9164f433d28f6887b45a07789290af1a1f6c45c9acaa9243fbbd2f032b6d351"});
 Object.assign(a.instrumentationStatus,{completionCodeCategory:"success",checkpointCount:36,lastCheckpoint:35,lastNativePhase:32});
 const pixelBytes=256;
 const pixels=e=>Array.from({length:pixelBytes},(_,i)=>{const x=Math.floor(i/4)%8,y=Math.floor(i/32),k=i%4;return (e===0?(x<4?[255,0,0,255]:[0,255,0,255]):e===3?(x<4?[255,0,0,255]:[255,255,0,255]):e===2&&x>=4?[255,255,0,255]:y<4?[0,0,255,255]:[255,255,255,255])[k]});
 const hash=b=>b.reduce((h,x)=>Math.imul(h^x,16777619)>>>0,2166136261),same=(x,y)=>x.filter((v,i)=>v===y[i]).length;
 const palette=[0,1,2].map(pixels);
 // A hypothetical red-left/yellow-right pattern independently reproduces the observed mixed aggregate.
 // It is a consistency check, not a claim that raw mixed pixels were retained or uniquely reconstructed.
 const candidate=pixels(3);
 equal(palette.map(p=>same(candidate,p)),[224,128,192],"candidate pattern count consistency");
 assert(hash(candidate)===2553336965,"candidate pattern hash consistency");
 const matrix=[[256,128,160],[256,128,160],[224,128,192],[224,128,192],[224,128,192],[128,256,192],[224,128,192]];
 const hashes=[518825605,518825605,2553336965,2553336965,2553336965,3605143557,2553336965],epoch=[0,1,2,0,0,2,0];
 equal(palette.map(hash),[518825605,3605143557,3629234917],"independent intended palettes");
 const n={machine:183,pointerBytes:8,uidMatches:1,pidMatches:1,tidMatches:1,displayInitialized:1,apiBound:1,rgbaPbufferConfigVerified:1,pbufferCreated:1,pbufferDimensionsVerified:1,contextCreated:1,clientVersionAdmitted:1,currentBindingVerified:1,glMajorAdmitted:1,arrayLimitsAdmitted:1,arrayTexturesCreated:1,allocatedLayers:2,arrayImmutableStorageVerified:1,arraySamplingStateVerified:1,layerUploads:2,uploadedBytes:512,framebufferNamesGenerated:2,layerAttachments:3,layerTargetChecks:8,layerPatchClears:1,patchedLayer:1,patchedPixels:32,targetTexturesCreated:1,targetAttachmentChecks:7,compiledShaders:2,linkedProgram:1,samplerUniformsLocated:2,vertexArrayCreated:1,samplerBindingsVerified:3,samplerDraws:3,samplerTargetClears:3,layerReadbacks:4,samplerReadbacks:3,retainedLayerBytesIdentical:224,patchLeftBytesIdentical:128,patchChangedBytes:32,patchUnchangedBytes:224,sampledBytesIdenticalToDirect:608,totalByteComparisons:1792,bindingsCleared:1,glObjectsDeleted:8,glErrorsAbsent:1,bindingReleased:1,contextDestroyed:1,surfaceDestroyed:1,displayTerminated:1,callerRetained:1,sampleFirstDirectMatches:224,samplePatchedDirectMatches:128,sampleReturnDirectMatches:256,eventCount:32};
 const prefixes=["firstLayer","secondLayer","patchedLayer","retainedLayer","sampleFirst","samplePatched","sampleReturn"];
 for(let i=0;i<7;i++){
  n[prefixes[i]+"Matches"]=matrix[i][epoch[i]];
  n[prefixes[i]+"Hash"]=hashes[i];
  for(let p=0;p<3;p++)n["read"+i+"Palette"+p+"Matches"]=matrix[i][p];
  n["read"+i+"SentinelBytes"]=0;
  for(let p=0;p<3;p++)if(matrix[i][p]===pixelBytes){equal(matrix[i],palette.map(q=>same(palette[p],q)),"exact palette row "+i);assert(hashes[i]===hash(palette[p]),"exact palette hash "+i);}
 }
 assert(Object.keys(n).length===98,"native schema");
 assert(n.patchChangedBytes+n.patchUnchangedBytes===pixelBytes&&n.sampleFirstDirectMatches+n.samplePatchedDirectMatches+n.sampleReturnDirectMatches===n.sampledBytesIdenticalToDirect&&n.totalByteComparisons===7*pixelBytes,"differential accounting");
 assert(same(palette[0],candidate)===n.retainedLayerBytesIdentical&&same(candidate,palette[1])===n.samplePatchedDirectMatches,"candidate differential consistency only");
 a.application={outcome:"diagnostic_complete",identityVerified:true,libraryLoaded:true,javaCallerRetained:true,native:n,trace:Array.from({length:32},(_,i)=>i+1),lastCompletedPhase:32,nativeDiagnostic:null};
 expected.oracleSelfTest={oracleSelfTestPassed:true,negativeControlsRejected:295,independentPaletteMatrixVerified:true,pixelMismatchCompletionAcceptedWithoutExactPass:true,sentinelAndPairComparisonBoundsVerified:true,strictOperationGuardsRequired:true,originalBatch75AcceptanceNotPromoted:true,enumNamespaceCollisionRejected:true,boundedCheckpointClassifierVerified:true,failedAssertionDiagnosticVerified:true};
 equal(r,expected,"record");
 return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,checkpointCount:36,nativeEvents:32,readbacks:7,expectedPaletteMatches:epoch.map((p,i)=>matrix[i][p]),paletteMatchMatrix:matrix,epochHashes:hashes,sentinelCounts:Array(7).fill(0),retainedLayerBytesIdentical:224,patchChangedBytes:32,patchUnchangedBytes:224,patchLeftBytesIdentical:128,samplerDirectMatches:[224,128,256],samplerDirectTotalMatches:608,totalByteComparisons:1792,initialLayer1DirectMatchesLayer0Exactly:true,postpatchLayer1SamplerMatchesOriginalLayer1Exactly:true,allOperationGuardsCompleted:true,retirementVerified:true,diagnosticCompleted:true,batch76ExactPixelOraclePassed:false,batch75AcceptanceRemainsFalse:true,rootCauseEstablished:false,nativeArm64RuntimeVerified:false,physicalGpuVerified:false,gameTextureLayerPathTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppTextureLayersDiagnosticArchiveNegatives(r,prior,sites,priorSites){
 let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x)),at=(x,path)=>path.reduce((v,k)=>v[k],x);
 const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyArmAppTextureLayersDiagnosticArchive(copy,prior,sites,priorSites)}catch(e){err=e}if(!err?.message.startsWith("ARM APP TEXTURE LAYERS DIAGNOSTIC: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
 const walk=(v,path)=>{
  if(v===null||typeof v!=="object")return;
  if(Array.isArray(v)){trial(path,a=>a.push(null));for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}}
  else{trial(path,a=>a.unexpectedRawField=1);for(const k of Object.keys(v))trial(path,a=>delete a[k]);}
  for(const [k,x] of Object.entries(v)){if(x!==null&&typeof x==="object")walk(x,[...path,k]);else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});}
 };walk(r,[]);
 trial(["aggregate"],a=>{a.batch76ExactPixelOraclePassed=true;a.batch76ExactTextureLayersVerified=true;a.nativeSelectiveLayerUpdateVerified=true;a.nativeArraySamplerPixelsVerified=true;});
 trial(["aggregate"],a=>{a.batch75AcceptanceRemainsFalse=false;a.translatedArm64TextureLayersVerified=true;});
 trial(["aggregate"],a=>a.rootCauseEstablished=true);
 trial(["aggregate","application","native"],a=>{a.secondLayerMatches=256;a.secondLayerHash=3605143557;a.read1Palette0Matches=128;a.read1Palette1Matches=256;a.read1Palette2Matches=192;});
 trial(["aggregate","application","native"],a=>{a.samplePatchedDirectMatches=256;a.sampledBytesIdenticalToDirect=736;});
 trial(["aggregate","application","native"],a=>a.rawPixels=[255,0,0,255]);
 for(const change of [s=>s.patchLayer=0,s=>s.patchRect[0]=0,s=>s.readbackEpochs.reverse(),s=>s.nativeCheckpointOffset=2,s=>s.checks[11].expression="out[i]==expected[i]",s=>s.checks[44].expression="true",s=>s.checks.pop()]){
  const bad=clone(sites);change(bad);let err;try{verifyArmAppTextureLayersDiagnosticArchive(r,prior,bad,priorSites)}catch(e){err=e}
  if(!err?.message.startsWith("ARM APP TEXTURE LAYERS DIAGNOSTIC: "))throw Error("site mapping mutation accepted");rejected++;
 }
 return rejected;
}

const armAppTextureLayersDiagnosticRecord=JSON.parse(readFileSync(new URL("./evidence/47656341281.json",import.meta.url),"utf8"));
const armAppTextureLayersDiagnosticSites=JSON.parse(readFileSync(new URL("./evidence/batch76-diagnostic-sites.json",import.meta.url),"utf8"));
const armAppTextureLayersDiagnosticArchive=verifyArmAppTextureLayersDiagnosticArchive(armAppTextureLayersDiagnosticRecord,armAppTextureLayersRecord,armAppTextureLayersDiagnosticSites,armAppTextureLayersSites);
const armAppTextureLayersDiagnosticNegatives=checkArmAppTextureLayersDiagnosticArchiveNegatives(armAppTextureLayersDiagnosticRecord,armAppTextureLayersRecord,armAppTextureLayersDiagnosticSites,armAppTextureLayersSites);
// Batch 77: paired FBO policies; identical observed pixel mismatch in both arms.
function verifyArmAppTextureLayersFboCompareArchive(r,prior,sites,priorSites){
 const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP TEXTURE LAYERS FBO COMPARE: "+msg)};
 const equal=(x,y,p)=>{
  if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
  assert(Array.isArray(x)===Array.isArray(y),p);
  const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
  for(const k of yk)equal(x[k],y[k],p+"."+k);
 };
 const clone=x=>JSON.parse(JSON.stringify(x)),run=47658252335,sourceRevision="985ba30181901b7107fb20310489f6a7c6522488";
 assert(prior.run===47656341281&&prior.aggregate.diagnosticCompleted===true&&prior.aggregate.batch76ExactPixelOraclePassed===false&&prior.aggregate.batch76ExactTextureLayersVerified===false&&prior.aggregate.batch75AcceptanceRemainsFalse===true,"prior failures preserved");
 const expectedSites=clone(priorSites);
 Object.assign(expectedSites,{description:"Batch77 paired FBO controls; native local sites and global checkpoints",expectedTraceLength:33,armPhaseSpan:34,arms:["reused","independent"],readbackEpochs:["sample0_initial","sample1_initial","direct0_initial","direct1_initial","direct1_patched","direct0_retained","sample0_retained","sample1_patched"]});
 for(const [id,expression] of [[12,"readIndex>=0&&readIndex<8&&epoch>=0&&epoch<3"],[32,"textures[0]!=0&&textures[1]!=0&&textures[0]!=textures[1]&&fb[0]!=0&&fb[1]!=0&&fb[2]!=0&&fb[0]!=fb[1]&&fb[0]!=fb[2]&&fb[1]!=fb[2]"],[43,"s.v[F_LAYER_ATTACHMENTS]==(arm==0?3:2)&&s.v[F_LAYER_TARGET_CHECKS]==8"],[45,"s.v[F_PAIR_0+p]<=256"],[46,"s.v[F_TOTAL_BYTE_COMPARISONS]==2048"],[48,"!glIsFramebuffer(fb[0])&&!glIsFramebuffer(fb[1])&&!glIsFramebuffer(fb[2])&&!glIsTexture(source)&&!glIsTexture(dest)&&!glIsVertexArray(vao)&&!glIsProgram(program)&&!glIsShader(vert)&&!glIsShader(frag)"]])expectedSites.checks[id-1].expression=expression;
 expectedSites.checks.push({id:56,expression:"(arm==0&&layer0==layer1)||(arm==1&&layer0!=layer1)"});
 equal(sites,expectedSites,"source map");
 const expected=clone(prior),a=expected.aggregate;
 Object.assign(expected,{run,job:146109627578,sourceRevision});
 Object.assign(a,{run:String(run),sourceRevision,evidenceKind:"owned_single_x86_64_app_translated_arm64_texture_layers_fbo_compare",batch77ReusedExact:false,batch77IndependentExact:false,batch77BothExact:false,batch76ExactAcceptanceRemainsFalse:true,batch77ExactTextureLayersVerified:false,outcome:"texture_layer_fbo_compare_completed_pixel_mismatch"});
 delete a.batch76ExactPixelOraclePassed;delete a.batch76ExactTextureLayersVerified;
 a.publicSdkInventory.availableGiBAtStart=87;
 Object.assign(a.packageIdentity,{librarySha256:"8269debe2abb511b37829055dc5e86d58f5aaadd634d68a663adff719c54af16",apkSha256:"2402c6357345774c393cf470b925fb613006473217e06c95bd2e3dfe94d1ac4f"});
 Object.assign(a.instrumentationStatus,{checkpointCount:71,lastCheckpoint:70,lastNativePhase:67});
 const pixelBytes=256;
 const pixels=e=>Array.from({length:pixelBytes},(_,i)=>{const x=Math.floor(i/4)%8,y=Math.floor(i/32),k=i%4;return (e===0?(x<4?[255,0,0,255]:[0,255,0,255]):e===3?(x<4?[255,0,0,255]:[255,255,0,255]):e===2&&x>=4?[255,255,0,255]:y<4?[0,0,255,255]:[255,255,255,255])[k]});
 const hash=b=>b.reduce((h,x)=>Math.imul(h^x,16777619)>>>0,2166136261),same=(x,y)=>x.filter((v,i)=>v===y[i]).length;
 const palettes=[0,1,2].map(pixels),candidate=pixels(3);
 equal(palettes.map(hash),[518825605,3605143557,3629234917],"intended palette hashes");
 equal(palettes.map(p=>same(candidate,p)),[224,128,192],"candidate consistency only");
 assert(hash(candidate)===2553336965,"candidate hash consistency only");
 const matrix=[[256,128,160],[128,256,192],[256,128,160],[256,128,160],[224,128,192],[224,128,192],[224,128,192],[128,256,192]];
 const hashes=[518825605,3605143557,518825605,518825605,2553336965,2553336965,2553336965,3605143557],epochs=[0,1,0,1,2,0,0,2];
 const pairs=[256,128,128,256,224,224,224,256];
 for(let i=0;i<8;i++)for(let p=0;p<3;p++)if(matrix[i][p]===pixelBytes){equal(matrix[i],palettes.map(q=>same(palettes[p],q)),"exact palette row "+i);assert(hashes[i]===hash(palettes[p]),"exact palette hash "+i);}
 const n={machine:183,pointerBytes:8,uidMatches:1,pidMatches:1,tidMatches:1,displayInitialized:1,apiBound:1,rgbaPbufferConfigVerified:1,pbufferCreated:1,pbufferDimensionsVerified:1,contextCreated:1,clientVersionAdmitted:1,currentBindingVerified:1,glMajorAdmitted:1,arrayLimitsAdmitted:1,arrayTexturesCreated:1,allocatedLayers:2,arrayImmutableStorageVerified:1,arraySamplingStateVerified:1,layerUploads:2,uploadedBytes:512,framebufferNamesGenerated:3,layerAttachments:3,layerTargetChecks:8,layerPatchClears:1,patchedLayer:1,patchedPixels:32,targetTexturesCreated:1,targetAttachmentChecks:9,compiledShaders:2,linkedProgram:1,samplerUniformsLocated:2,vertexArrayCreated:1,samplerBindingsVerified:4,samplerDraws:4,samplerTargetClears:4,layerReadbacks:4,samplerReadbacks:4,arm:0,patchLeftBytesIdentical:128,totalByteComparisons:2048,bindingsCleared:1,glObjectsDeleted:9,glErrorsAbsent:1,bindingReleased:1,contextDestroyed:1,surfaceDestroyed:1,displayTerminated:1,callerRetained:1,eventCount:33};
 for(let i=0;i<8;i++){
  n["read"+i+"Matches"]=matrix[i][epochs[i]];n["read"+i+"Hash"]=hashes[i];
  for(let p=0;p<3;p++)n["read"+i+"Palette"+p+"Matches"]=matrix[i][p];
  n["read"+i+"SentinelBytes"]=0;
 }
 const pairKeys=["initialSample0Direct","initialSample1Direct","patchedDirectSample1","retainedDirectSample0","directLayer0Retained","sampleLayer0Retained","directLayer1BeforeAfter","sampleLayer1BeforeAfter"];
 for(let i=0;i<8;i++)n[pairKeys[i]+"Matches"]=pairs[i];
 assert(Object.keys(n).length===106&&n.totalByteComparisons===8*pixelBytes,"native schema/accounting");
 assert(same(candidate,palettes[0])===224&&same(candidate,palettes[1])===128,"candidate differential consistency only");
 const independent={...n,arm:1,layerAttachments:2};
 a.application={outcome:"diagnostic_complete",identityVerified:true,libraryLoaded:true,javaCallerRetained:true,native:{reused:n,independent},trace:[...Array.from({length:33},(_,i)=>i+1),...Array.from({length:33},(_,i)=>i+35)],lastCompletedPhase:67,nativeDiagnostic:null};
 expected.oracleSelfTest={oracleSelfTestPassed:true,negativeControlsRejected:602,twoFreshContextArmReportsRequired:true,prepatchSamplerBothLayersRequired:true,independentPaletteMatrixVerified:true,pixelMismatchCompletionAcceptedWithoutExactPass:true,sentinelAndPairComparisonBoundsVerified:true,strictOperationGuardsRequired:true,priorAcceptanceNotPromoted:true,enumNamespaceCollisionRejected:true,boundedCheckpointClassifierVerified:true,failedAssertionDiagnosticVerified:true};
 equal(r,expected,"record");
 const first=prior.aggregate.application.native;
 assert(first.firstLayerHash===hashes[2]&&first.secondLayerHash===hashes[3]&&first.patchedLayerHash===hashes[4]&&first.retainedLayerHash===hashes[5]&&first.sampleFirstHash===hashes[6]&&first.samplePatchedHash===hashes[7],"Batch76 overlapping observed hash agreement");
 return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,checkpointCount:71,eventsPerArm:33,armOrder:["reused","independent"],layerAttachments:[3,2],readbacksPerArm:8,totalByteComparisons:4096,expectedPaletteMatchesPerArm:epochs.map((p,i)=>matrix[i][p]),paletteMatchMatrixPerArm:matrix,epochHashesPerArm:hashes,pairMatchesPerArm:pairs,sentinelCountsPerArm:Array(8).fill(0),prepatchSamplerBothLayersExact:true,initialLayer1DirectMatchesLayer0Exactly:true,postpatchLayer1SamplerMatchesOriginalLayer1Exactly:true,observedPixelMetricsSameAcrossArms:true,separateFboDidNotResolveObservedMismatch:true,allOperationGuardsCompleted:true,retirementVerified:true,diagnosticCompleted:true,batch77ReusedExact:false,batch77IndependentExact:false,batch77BothExact:false,batch75AcceptanceRemainsFalse:true,batch76ExactAcceptanceRemainsFalse:true,rootCauseEstablished:false,nativeArm64RuntimeVerified:false,physicalGpuVerified:false,gameTextureLayerPathTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppTextureLayersFboCompareArchiveNegatives(r,prior,sites,priorSites){
 let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x)),at=(x,path)=>path.reduce((v,k)=>v[k],x);
 const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyArmAppTextureLayersFboCompareArchive(copy,prior,sites,priorSites)}catch(e){err=e}if(!err?.message.startsWith("ARM APP TEXTURE LAYERS FBO COMPARE: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
 const walk=(v,path)=>{
  if(v===null||typeof v!=="object")return;
  if(Array.isArray(v)){trial(path,a=>a.push(null));for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}}
  else{trial(path,a=>a.unexpectedRawField=1);for(const k of Object.keys(v))trial(path,a=>delete a[k]);}
  for(const [k,x] of Object.entries(v)){if(x!==null&&typeof x==="object")walk(x,[...path,k]);else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});}
 };walk(r,[]);
 trial(["aggregate"],a=>{a.batch77IndependentExact=true;a.batch77ExactTextureLayersVerified=true;});
 trial(["aggregate"],a=>{a.batch75AcceptanceRemainsFalse=false;a.batch76ExactAcceptanceRemainsFalse=false;});
 trial(["aggregate"],a=>a.rootCauseEstablished=true);
 trial(["aggregate","application","native"],a=>{[a.reused,a.independent]=[a.independent,a.reused]});
 trial(["aggregate","application","native","independent"],a=>{a.read3Matches=256;a.read3Hash=3605143557;a.read3Palette0Matches=128;a.read3Palette1Matches=256;a.read3Palette2Matches=192;});
 trial(["aggregate","application","native","reused"],a=>a.rawPixels=[255,0,0,255]);
 for(const change of [s=>s.arms.reverse(),s=>s.armPhaseSpan=33,s=>s.readbackEpochs.reverse(),s=>s.checks[42].expression="true",s=>s.checks.pop()]){
  const bad=clone(sites);change(bad);let err;try{verifyArmAppTextureLayersFboCompareArchive(r,prior,bad,priorSites)}catch(e){err=e}
  if(!err?.message.startsWith("ARM APP TEXTURE LAYERS FBO COMPARE: "))throw Error("site mapping mutation accepted");rejected++;
 }
 return rejected;
}

const armAppTextureLayersFboCompareRecord=JSON.parse(readFileSync(new URL("./evidence/47658252335.json",import.meta.url),"utf8"));
const armAppTextureLayersFboCompareSites=JSON.parse(readFileSync(new URL("./evidence/batch77-diagnostic-sites.json",import.meta.url),"utf8"));
const armAppTextureLayersFboCompareArchive=verifyArmAppTextureLayersFboCompareArchive(armAppTextureLayersFboCompareRecord,armAppTextureLayersDiagnosticRecord,armAppTextureLayersFboCompareSites,armAppTextureLayersDiagnosticSites);
const armAppTextureLayersFboCompareNegatives=checkArmAppTextureLayersFboCompareArchiveNegatives(armAppTextureLayersFboCompareRecord,armAppTextureLayersDiagnosticRecord,armAppTextureLayersFboCompareSites,armAppTextureLayersDiagnosticSites);
// Batch 78: native x86_64 control; same observed mismatch without ARM64 execution.
function verifyX86AppTextureLayersFboControlArchive(r,prior,sites,priorSites){
 const assert=(ok,msg)=>{if(!ok)throw Error("X86 APP TEXTURE LAYERS FBO CONTROL: "+msg)};
 const equal=(x,y,p)=>{
  if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
  assert(Array.isArray(x)===Array.isArray(y),p);
  const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
  for(const k of yk)equal(x[k],y[k],p+"."+k);
 };
 const clone=x=>JSON.parse(JSON.stringify(x)),run=47659910581,sourceRevision="7d37c3fca34a39de3c0680939c8d85c79c9288f0";
 assert(prior.run===47658252335&&prior.aggregate.packageIdentity.elfMachine===183&&prior.aggregate.installedArm64AbiSelected===true&&prior.aggregate.batch77ReusedExact===false&&prior.aggregate.batch77IndependentExact===false&&prior.aggregate.batch77BothExact===false&&prior.aggregate.batch75AcceptanceRemainsFalse===true&&prior.aggregate.batch76ExactAcceptanceRemainsFalse===true,"prior translated control and failures preserved");
 equal(sites,{...priorSites,description:"Batch78 native x86_64 control; Batch77 local sites and global checkpoints unchanged"},"source map");
 const expected=clone(prior),a=expected.aggregate;
 Object.assign(expected,{run,job:146114839904,sourceRevision});
 for(const key of ["batch77ReusedExact","batch77IndependentExact","batch77BothExact","batch77ExactTextureLayersVerified","translationAdvertisementVerified","arm64InstallAttempted","installedArm64AbiSelected","translationAdmission"])delete a[key];
 Object.assign(a,{run:String(run),sourceRevision,evidenceKind:"owned_single_x86_64_app_native_x86_64_texture_layers_fbo_control",batch78ReusedExact:false,batch78IndependentExact:false,batch78BothExact:false,batch77ExactAcceptanceRemainsFalse:true,comparableGuestConfigurationVerified:true,nativeX8664ControlCompleted:true,translationCausationEstablished:false,x86_64InstallAttempted:true,installedX8664AbiSelected:true,batch78ExactTextureLayersVerified:false,comparableGuestConfiguration:{x86_64AbiAdvertised:true,arm64AbiAdvertised:true,bridgeMatchesExpected:true},outcome:"native_x86_64_texture_layer_fbo_control_completed_pixel_mismatch"});
 Object.assign(a.packageIdentity,{elfMachine:62,librarySha256:"6a05c4f17eefb83224240bcc20362ffe0afc4d010c150bd019f9a9ab25219701",apkSha256:"6145f839f0b0dc5f911707ed44599b318c1520b3fd66fcdd0cf9e9c133df84f8"});
 for(const arm of ["reused","independent"])a.application.native[arm].machine=62;
 Object.assign(expected.oracleSelfTest,{negativeControlsRejected:608,nativeX8664ElfAndPackageAdmissionRequired:true,comparableGuestConfigurationRequired:true});
 equal(r,expected,"record");
 const pixels=e=>Array.from({length:256},(_,i)=>{const x=Math.floor(i/4)%8,y=Math.floor(i/32),k=i%4;return (e===0?(x<4?[255,0,0,255]:[0,255,0,255]):e===3?(x<4?[255,0,0,255]:[255,255,0,255]):e===2&&x>=4?[255,255,0,255]:y<4?[0,0,255,255]:[255,255,255,255])[k]});
 const hash=b=>b.reduce((h,x)=>Math.imul(h^x,16777619)>>>0,2166136261),same=(x,y)=>x.filter((v,i)=>v===y[i]).length;
 const palettes=[0,1,2].map(pixels),candidate=pixels(3),epochs=[0,1,0,1,2,0,0,2];
 const matrix=[[256,128,160],[128,256,192],[256,128,160],[256,128,160],[224,128,192],[224,128,192],[224,128,192],[128,256,192]];
 const hashes=[518825605,3605143557,518825605,518825605,2553336965,2553336965,2553336965,3605143557];
 equal(palettes.map(hash),[518825605,3605143557,3629234917],"independent intended palette hashes");
 equal(palettes.map(p=>same(candidate,p)),[224,128,192],"candidate consistency only");assert(hash(candidate)===2553336965,"candidate hash consistency only");
 const pairKeys=["initialSample0Direct","initialSample1Direct","patchedDirectSample1","retainedDirectSample0","directLayer0Retained","sampleLayer0Retained","directLayer1BeforeAfter","sampleLayer1BeforeAfter"],pairMatches=[256,128,128,256,224,224,224,256];
 for(const arm of ["reused","independent"]){
  const n=r.aggregate.application.native[arm],old=prior.aggregate.application.native[arm];
  assert(Object.keys(n).length===106&&n.machine===62&&n.totalByteComparisons===2048,"native schema and identity");
  const {machine,...metrics}=n,{machine:oldMachine,...oldMetrics}=old;
  assert(oldMachine===183,"translated machine");equal(metrics,oldMetrics,"all other observed arm fields equal "+arm);
  for(let i=0;i<8;i++){
   equal([0,1,2].map(p=>n["read"+i+"Palette"+p+"Matches"]),matrix[i],"palette row "+arm+i);
   assert(n["read"+i+"Matches"]===matrix[i][epochs[i]]&&n["read"+i+"Hash"]===hashes[i]&&n["read"+i+"SentinelBytes"]===0,"readback "+arm+i);
   for(let p=0;p<3;p++)if(matrix[i][p]===256){equal(matrix[i],palettes.map(q=>same(palettes[p],q)),"exact row");assert(hashes[i]===hash(palettes[p]),"exact hash");}
  }
  equal(pairKeys.map(k=>n[k+"Matches"]),pairMatches,"observed byte-pair counts "+arm);
 }
 return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:62,translatedComparatorElfMachine:183,installedX8664AbiSelected:true,checkpointCount:71,eventsPerArm:33,readbacksPerArm:8,totalByteComparisons:4096,expectedPaletteMatchesPerArm:epochs.map((p,i)=>matrix[i][p]),paletteMatchMatrixPerArm:matrix,epochHashesPerArm:hashes,pairMatchesPerArm:pairMatches,sameObservedMetricsExceptMachineAcrossArchitectures:true,prepatchSamplerBothLayersExact:true,separateFboDidNotResolveObservedMismatch:true,observedMismatchDoesNotRequireArmTranslation:true,allOperationGuardsCompleted:true,retirementVerified:true,diagnosticCompleted:true,batch78ReusedExact:false,batch78IndependentExact:false,batch78BothExact:false,batch75AcceptanceRemainsFalse:true,batch76ExactAcceptanceRemainsFalse:true,batch77ExactAcceptanceRemainsFalse:true,translationCausationEstablished:false,rootCauseEstablished:false,nativeArm64RuntimeVerified:false,physicalGpuVerified:false,gameTextureLayerPathTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkX86AppTextureLayersFboControlArchiveNegatives(r,prior,sites,priorSites){
 let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x)),at=(x,path)=>path.reduce((v,k)=>v[k],x);
 const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyX86AppTextureLayersFboControlArchive(copy,prior,sites,priorSites)}catch(e){err=e}if(!err?.message.startsWith("X86 APP TEXTURE LAYERS FBO CONTROL: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
 const walk=(v,path)=>{
  if(v===null||typeof v!=="object")return;
  if(Array.isArray(v)){trial(path,a=>a.push(null));for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}}
  else{trial(path,a=>a.unexpectedRawField=1);for(const k of Object.keys(v))trial(path,a=>delete a[k]);}
  for(const [k,x] of Object.entries(v)){if(x!==null&&typeof x==="object")walk(x,[...path,k]);else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});}
 };walk(r,[]);
 trial(["aggregate"],a=>{a.batch78BothExact=true;a.batch78ExactTextureLayersVerified=true;});
 trial(["aggregate"],a=>{a.batch75AcceptanceRemainsFalse=false;a.batch76ExactAcceptanceRemainsFalse=false;a.batch77ExactAcceptanceRemainsFalse=false;});
 trial(["aggregate"],a=>{a.translationCausationEstablished=true;a.rootCauseEstablished=true;});
 trial(["aggregate"],a=>{a.packageIdentity.elfMachine=183;a.application.native.reused.machine=183;a.application.native.independent.machine=183;});
 trial(["aggregate"],a=>{a.installedX8664AbiSelected=false;a.installedArm64AbiSelected=true;});
 trial(["aggregate","application","native"],a=>{[a.reused,a.independent]=[a.independent,a.reused]});
 trial(["aggregate","application","native","independent"],a=>{a.read3Matches=256;a.read3Hash=3605143557;a.read3Palette0Matches=128;a.read3Palette1Matches=256;a.read3Palette2Matches=192;});
 trial(["aggregate","application","native","reused"],a=>a.rawPixels=[255,0,0,255]);
 for(const change of [s=>s.arms.reverse(),s=>s.armPhaseSpan=33,s=>s.readbackEpochs.reverse(),s=>s.checks[42].expression="true",s=>s.checks.pop()]){
  const bad=clone(sites);change(bad);let err;try{verifyX86AppTextureLayersFboControlArchive(r,prior,bad,priorSites)}catch(e){err=e}
  if(!err?.message.startsWith("X86 APP TEXTURE LAYERS FBO CONTROL: "))throw Error("site mapping mutation accepted");rejected++;
 }
 return rejected;
}

const x86AppTextureLayersFboControlRecord=JSON.parse(readFileSync(new URL("./evidence/47659910581.json",import.meta.url),"utf8"));
const x86AppTextureLayersFboControlSites=JSON.parse(readFileSync(new URL("./evidence/batch78-diagnostic-sites.json",import.meta.url),"utf8"));
const x86AppTextureLayersFboControlArchive=verifyX86AppTextureLayersFboControlArchive(x86AppTextureLayersFboControlRecord,armAppTextureLayersFboCompareRecord,x86AppTextureLayersFboControlSites,armAppTextureLayersFboCompareSites);
const x86AppTextureLayersFboControlNegatives=checkX86AppTextureLayersFboControlArchiveNegatives(x86AppTextureLayersFboControlRecord,armAppTextureLayersFboCompareRecord,x86AppTextureLayersFboControlSites,armAppTextureLayersFboCompareSites);
// Batch 79: native x86_64 layer upload works; direct layer1 read remains mismatched.
function verifyX86AppTextureLayersUploadControlArchive(r,prior,sites,priorSites){
 const assert=(ok,msg)=>{if(!ok)throw Error("X86 APP TEXTURE LAYERS UPLOAD CONTROL: "+msg)};
 const equal=(x,y,p)=>{
  if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
  assert(Array.isArray(x)===Array.isArray(y),p);
  const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
  for(const k of yk)equal(x[k],y[k],p+"."+k);
 };
 const clone=x=>JSON.parse(JSON.stringify(x)),run=47661933528,sourceRevision="527ead211509c3cb683dc2f000b55ffb3b9ecd21";
 assert(prior.run===47659910581&&prior.aggregate.packageIdentity.elfMachine===62&&prior.aggregate.installedX8664AbiSelected===true&&prior.aggregate.batch78BothExact===false&&prior.aggregate.batch78ExactTextureLayersVerified===false&&prior.aggregate.batch75AcceptanceRemainsFalse===true&&prior.aggregate.batch76ExactAcceptanceRemainsFalse===true&&prior.aggregate.batch77ExactAcceptanceRemainsFalse===true,"prior x86 control and failures preserved");
 const expectedSites=clone(priorSites);
 Object.assign(expectedSites,{description:"Batch79 native x86_64 upload control; layer FBO attachments only after post-upload sampling",readbackEpochs:["sample0_initial","sample1_initial","sample0_after_upload","sample1_after_upload","direct0_after_upload","direct1_after_upload","sample0_after_direct","sample1_after_direct"],patchMethod:"glTexSubImage3D"});
 expectedSites.checks[35].expression="s.v[F_LAYER_ATTACHMENTS]==0&&!glIsFramebuffer(fb[0])&&!glIsFramebuffer(fb[1])&&get_int(GL_ACTIVE_TEXTURE)==GL_TEXTURE0&&(GLuint)get_int(GL_TEXTURE_BINDING_2D_ARRAY)==source&&get_int(GL_PIXEL_UNPACK_BUFFER_BINDING)==0&&get_int(GL_UNPACK_ALIGNMENT)==1&&get_int(GL_UNPACK_ROW_LENGTH)==0&&get_int(GL_UNPACK_IMAGE_HEIGHT)==0&&get_int(GL_UNPACK_SKIP_ROWS)==0&&get_int(GL_UNPACK_SKIP_PIXELS)==0&&get_int(GL_UNPACK_SKIP_IMAGES)==0";
 expectedSites.checks[42].expression="s.v[F_LAYER_ATTACHMENTS]==2&&s.v[F_LAYER_TARGET_CHECKS]==4";
 equal(sites,expectedSites,"source map");
 const expected=clone(prior),a=expected.aggregate;
 Object.assign(expected,{run,job:146121195509,sourceRevision});
 for(const k of ["batch78ReusedExact","batch78IndependentExact","batch78BothExact","batch78ExactTextureLayersVerified"])delete a[k];
 const stage={uploadSamplingExact:true,directReadbackExact:false,postDirectSamplingExact:true};
 Object.assign(a,{run:String(run),sourceRevision,evidenceKind:"owned_single_x86_64_app_native_x86_64_texture_layers_upload_control",nativeSelectiveLayerUpdateVerified:true,nativeArraySamplerPixelsVerified:true,batch79ReusedExact:false,batch79IndependentExact:false,batch79BothExact:false,batch78ExactAcceptanceRemainsFalse:true,batch79UploadSamplingExact:true,batch79DirectReadbackExact:false,batch79PostDirectSamplingExact:true,batch79PerArmStageExact:{reused:{...stage},independent:{...stage}},batch79ExactTextureLayersVerified:false,outcome:"native_x86_64_texture_layer_upload_control_completed_pixel_mismatch"});
 Object.assign(a.packageIdentity,{librarySha256:"3c21934b252727a0ac1635e341cb54b50c7df954af8a141147ee8774c9495679",apkSha256:"cee2277decc3358b2681e2f9f3e0bbd9537cbe6b8c54e18be445a8fb852cb1ea"});
 const pixels=e=>Array.from({length:256},(_,i)=>{const x=Math.floor(i/4)%8,y=Math.floor(i/32),k=i%4;return (e===0?(x<4?[255,0,0,255]:[0,255,0,255]):e===2&&x>=4?[255,255,0,255]:y<4?[0,0,255,255]:[255,255,255,255])[k]});
 const hash=b=>b.reduce((h,x)=>Math.imul(h^x,16777619)>>>0,2166136261),same=(x,y)=>x.filter((v,i)=>v===y[i]).length;
 const palettes=[0,1,2].map(pixels),epochs=[0,1,0,2,0,2,0,2],observedEpochs=[0,1,0,2,0,0,0,2],observed=observedEpochs.map(i=>palettes[i]);
 const matrix=observed.map(b=>palettes.map(p=>same(b,p))),hashes=observed.map(hash),matches=epochs.map((p,i)=>matrix[i][p]);
 equal(palettes.map(hash),[518825605,3605143557,3629234917],"independent intended palette hashes");
 equal(matches,[256,256,256,256,256,160,256,256],"observed intended matches");
 const pairKeys=["sample0BeforeAfterPatchMatches","sample1BeforeAfterPatchMatches","sample0AfterPatchDirectMatches","sample1AfterPatchDirectMatches","sample0BeforeAfterDirectMatches","sample1BeforeAfterDirectMatches","direct0FinalSampleMatches","direct1FinalSampleMatches"],pairIndices=[[0,2],[1,3],[2,4],[3,5],[2,6],[3,7],[4,6],[5,7]],pairMatches=pairIndices.map(([x,y])=>same(observed[x],observed[y]));
 equal(pairMatches,[256,192,256,160,256,256,256,160],"observed pair counts");
 const patchLeft=observed[1].filter((b,i)=>(Math.floor(i/4)%8)<4&&b===observed[3][i]).length;
 assert(patchLeft===128,"patch left retained");
 for(const arm of ["reused","independent"]){
  const n=a.application.native[arm];
  for(const k of ["layerPatchClears","initialSample0DirectMatches","initialSample1DirectMatches","patchedDirectSample1Matches","retainedDirectSample0Matches","directLayer0RetainedMatches","sampleLayer0RetainedMatches","directLayer1BeforeAfterMatches","sampleLayer1BeforeAfterMatches"])delete n[k];
  Object.assign(n,{layerAttachments:2,layerTargetChecks:4,layerPatchUploads:1,targetAttachmentChecks:13,samplerBindingsVerified:6,samplerDraws:6,samplerTargetClears:6,layerReadbacks:2,samplerReadbacks:6,patchLeftBytesIdentical:patchLeft,patchUploadedBytes:128,noLayerFboBeforePatchVerified:1});
  for(let i=0;i<8;i++){
   n["read"+i+"Matches"]=matches[i];n["read"+i+"Hash"]=hashes[i];
   for(let p=0;p<3;p++)n["read"+i+"Palette"+p+"Matches"]=matrix[i][p];
   n["read"+i+"SentinelBytes"]=0;n[pairKeys[i]]=pairMatches[i];
  }
  assert(Object.keys(n).length===108&&n.totalByteComparisons===2048,"native schema and accounting");
 }
 Object.assign(expected.oracleSelfTest,{negativeControlsRejected:622,uploadSamplingDirectAndPostDirectSeparated:true,noLayerFboBeforePatchRequired:true});
 equal(r,expected,"record");
 return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:62,installedX8664AbiSelected:true,checkpointCount:71,eventsPerArm:33,readbacksPerArm:8,totalByteComparisons:4096,expectedPaletteMatchesPerArm:matches,paletteMatchMatrixPerArm:matrix,epochHashesPerArm:hashes,pairMatchesPerArm:pairMatches,initialAndUpdatedSamplingExact:true,uploadSamplingExact:true,directReadbackExact:false,postDirectSamplingExact:true,initialLayer0Retained:true,layer1ExpectedPatchBytesChanged:64,layer1LeftBytesRetained:128,directLayer1ReturnsLayer0Exactly:true,observedSamplingUnchangedAfterDirectReadback:true,allOperationGuardsCompleted:true,retirementVerified:true,diagnosticCompleted:true,batch79BothExact:false,batch75AcceptanceRemainsFalse:true,batch76ExactAcceptanceRemainsFalse:true,batch77ExactAcceptanceRemainsFalse:true,batch78ExactAcceptanceRemainsFalse:true,fboTargetWriteRepairVerified:false,translationCausationEstablished:false,rootCauseEstablished:false,nativeArm64RuntimeVerified:false,physicalGpuVerified:false,gameTextureLayerPathTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkX86AppTextureLayersUploadControlArchiveNegatives(r,prior,sites,priorSites){
 let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x)),at=(x,path)=>path.reduce((v,k)=>v[k],x);
 const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyX86AppTextureLayersUploadControlArchive(copy,prior,sites,priorSites)}catch(e){err=e}if(!err?.message.startsWith("X86 APP TEXTURE LAYERS UPLOAD CONTROL: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
 const walk=(v,path)=>{
  if(v===null||typeof v!=="object")return;
  if(Array.isArray(v)){trial(path,a=>a.push(null));for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}}
  else{trial(path,a=>a.unexpectedRawField=1);for(const k of Object.keys(v))trial(path,a=>delete a[k]);}
  for(const [k,x] of Object.entries(v)){if(x!==null&&typeof x==="object")walk(x,[...path,k]);else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});}
 };walk(r,[]);
 trial(["aggregate"],a=>{a.batch79BothExact=true;a.batch79ExactTextureLayersVerified=true;a.batch79DirectReadbackExact=true;});
 trial(["aggregate"],a=>{a.batch79UploadSamplingExact=false;a.batch79PostDirectSamplingExact=false;});
 trial(["aggregate"],a=>{a.batch75AcceptanceRemainsFalse=false;a.batch76ExactAcceptanceRemainsFalse=false;a.batch77ExactAcceptanceRemainsFalse=false;a.batch78ExactAcceptanceRemainsFalse=false;});
 trial(["aggregate"],a=>{a.fboTargetWriteRepairVerified=true;a.rootCauseEstablished=true;});
 trial(["aggregate","batch79PerArmStageExact","reused"],a=>a.directReadbackExact=true);
 trial(["aggregate","application","native"],a=>{[a.reused,a.independent]=[a.independent,a.reused]});
 trial(["aggregate","application","native","independent"],a=>{a.read5Matches=256;a.read5Hash=3629234917;a.read5Palette0Matches=160;a.read5Palette1Matches=192;a.read5Palette2Matches=256;});
 trial(["aggregate","application","native","reused"],a=>{a.layerPatchClears=1;a.layerPatchUploads=0;});
 trial(["aggregate","application","native","reused"],a=>a.rawPixels=[255,0,0,255]);
 for(const change of [s=>s.arms.reverse(),s=>s.armPhaseSpan=33,s=>s.readbackEpochs.reverse(),s=>s.checks[35].expression="true",s=>s.checks.pop(),s=>s.patchMethod="glClear"]){
  const bad=clone(sites);change(bad);let err;try{verifyX86AppTextureLayersUploadControlArchive(r,prior,bad,priorSites)}catch(e){err=e}
  if(!err?.message.startsWith("X86 APP TEXTURE LAYERS UPLOAD CONTROL: "))throw Error("site mapping mutation accepted");rejected++;
 }
 return rejected;
}

const x86AppTextureLayersUploadControlRecord=JSON.parse(readFileSync(new URL("./evidence/47661933528.json",import.meta.url),"utf8"));
const x86AppTextureLayersUploadControlSites=JSON.parse(readFileSync(new URL("./evidence/batch79-diagnostic-sites.json",import.meta.url),"utf8"));
const x86AppTextureLayersUploadControlArchive=verifyX86AppTextureLayersUploadControlArchive(x86AppTextureLayersUploadControlRecord,x86AppTextureLayersFboControlRecord,x86AppTextureLayersUploadControlSites,x86AppTextureLayersFboControlSites);
const x86AppTextureLayersUploadControlNegatives=checkX86AppTextureLayersUploadControlArchiveNegatives(x86AppTextureLayersUploadControlRecord,x86AppTextureLayersFboControlRecord,x86AppTextureLayersUploadControlSites,x86AppTextureLayersFboControlSites);
// Batch 80: translated ARM64 control, same narrow upload/sampling success and direct read mismatch.
function verifyArmAppTextureLayersUploadControlArchive(r,prior,sites,priorSites){
 const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP TEXTURE LAYERS UPLOAD CONTROL: "+msg)};
 const equal=(x,y,p)=>{
  if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
  assert(Array.isArray(x)===Array.isArray(y),p);
  const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
  for(const k of yk)equal(x[k],y[k],p+"."+k);
 };
 const clone=x=>JSON.parse(JSON.stringify(x)),run=47663882204,sourceRevision="e775f5bdb796cfb333a9ae3241f4e28f3bafb497";
 assert(prior.run===47661933528&&prior.aggregate.packageIdentity.elfMachine===62&&prior.aggregate.installedX8664AbiSelected===true&&prior.aggregate.batch79BothExact===false&&prior.aggregate.batch79ExactTextureLayersVerified===false&&prior.aggregate.batch79UploadSamplingExact===true&&prior.aggregate.batch79DirectReadbackExact===false&&prior.aggregate.batch79PostDirectSamplingExact===true&&prior.aggregate.batch75AcceptanceRemainsFalse===true&&prior.aggregate.batch76ExactAcceptanceRemainsFalse===true&&prior.aggregate.batch77ExactAcceptanceRemainsFalse===true&&prior.aggregate.batch78ExactAcceptanceRemainsFalse===true,"prior narrow acceptance and failures preserved");
 equal(sites,{...priorSites,description:"Batch80 translated ARM64 control; Batch79 local sites and global checkpoints unchanged"},"source map");
 const expected=clone(prior),a=expected.aggregate;
 Object.assign(expected,{run,job:146127365896,sourceRevision});
 for(const key of Object.keys(a).filter(k=>k.startsWith("batch79"))){a[key.replace("batch79","batch80")]=a[key];delete a[key];}
 for(const k of ["nativeX8664ControlCompleted","x86_64InstallAttempted","installedX8664AbiSelected"])delete a[k];
 Object.assign(a,{run:String(run),sourceRevision,evidenceKind:"owned_single_x86_64_app_translated_arm64_texture_layers_upload_control",batch79ExactAcceptanceRemainsFalse:true,translatedArm64UploadControlCompleted:true,arm64InstallAttempted:true,installedArm64AbiSelected:true,outcome:"translated_arm64_texture_layer_upload_control_completed_pixel_mismatch"});
 Object.assign(a.packageIdentity,{elfMachine:183,librarySha256:"14ab9c5c1eadaa41640d41e718313db004d980dda87360c08600d920775826f7",apkSha256:"1bb64249a98e03f4688130a2630593e972309b7143321304e86eb5f6e670f747"});
 for(const arm of ["reused","independent"])a.application.native[arm].machine=183;
 delete expected.oracleSelfTest.nativeX8664ElfAndPackageAdmissionRequired;
 expected.oracleSelfTest.translatedArm64ElfAndPackageAdmissionRequired=true;
 equal(r,expected,"record");
 const pixels=e=>Array.from({length:256},(_,i)=>{const x=Math.floor(i/4)%8,y=Math.floor(i/32),k=i%4;return (e===0?(x<4?[255,0,0,255]:[0,255,0,255]):e===2&&x>=4?[255,255,0,255]:y<4?[0,0,255,255]:[255,255,255,255])[k]});
 const hash=b=>b.reduce((h,x)=>Math.imul(h^x,16777619)>>>0,2166136261),same=(x,y)=>x.filter((v,i)=>v===y[i]).length;
 const palettes=[0,1,2].map(pixels),epochs=[0,1,0,2,0,2,0,2],observedEpochs=[0,1,0,2,0,0,0,2],observed=observedEpochs.map(i=>palettes[i]);
 const matrix=observed.map(b=>palettes.map(p=>same(b,p))),hashes=observed.map(hash),matches=epochs.map((p,i)=>matrix[i][p]);
 equal(palettes.map(hash),[518825605,3605143557,3629234917],"independent palette hashes");equal(matches,[256,256,256,256,256,160,256,256],"intended matches");
 const pairKeys=["sample0BeforeAfterPatchMatches","sample1BeforeAfterPatchMatches","sample0AfterPatchDirectMatches","sample1AfterPatchDirectMatches","sample0BeforeAfterDirectMatches","sample1BeforeAfterDirectMatches","direct0FinalSampleMatches","direct1FinalSampleMatches"],pairIndices=[[0,2],[1,3],[2,4],[3,5],[2,6],[3,7],[4,6],[5,7]],pairs=pairIndices.map(([x,y])=>same(observed[x],observed[y]));
 equal(pairs,[256,192,256,160,256,256,256,160],"observed byte-pair counts");
 for(const arm of ["reused","independent"]){
  const n=r.aggregate.application.native[arm],old=prior.aggregate.application.native[arm];
  assert(Object.keys(n).length===108&&n.machine===183&&n.totalByteComparisons===2048&&n.noLayerFboBeforePatchVerified===1&&n.patchUploadedBytes===128,"native identity, guards and schema");
  const {machine,...metrics}=n,{machine:oldMachine,...oldMetrics}=old;
  assert(oldMachine===62,"x86 comparator machine");equal(metrics,oldMetrics,"all other observed arm fields equal "+arm);
  for(let i=0;i<8;i++){
   equal([0,1,2].map(p=>n["read"+i+"Palette"+p+"Matches"]),matrix[i],"palette row "+arm+i);
   assert(n["read"+i+"Matches"]===matches[i]&&n["read"+i+"Hash"]===hashes[i]&&n["read"+i+"SentinelBytes"]===0,"readback "+arm+i);
  }
  equal(pairKeys.map(k=>n[k]),pairs,"pair counts "+arm);
  assert(n.patchLeftBytesIdentical===128,"left patch preservation");
 }
 return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,nativeX8664ComparatorElfMachine:62,installedArm64AbiSelected:true,checkpointCount:71,eventsPerArm:33,readbacksPerArm:8,totalByteComparisons:4096,expectedPaletteMatchesPerArm:matches,paletteMatchMatrixPerArm:matrix,epochHashesPerArm:hashes,pairMatchesPerArm:pairs,sameObservedMetricsExceptMachineAcrossArchitectures:true,uploadSamplingExact:true,directReadbackExact:false,postDirectSamplingExact:true,directLayer1ReturnsLayer0Exactly:true,observedSamplingUnchangedAfterDirectReadback:true,allOperationGuardsCompleted:true,retirementVerified:true,diagnosticCompleted:true,batch80BothExact:false,batch75AcceptanceRemainsFalse:true,batch76ExactAcceptanceRemainsFalse:true,batch77ExactAcceptanceRemainsFalse:true,batch78ExactAcceptanceRemainsFalse:true,batch79ExactAcceptanceRemainsFalse:true,fboTargetWriteRepairVerified:false,translationCausationEstablished:false,rootCauseEstablished:false,nativeArm64RuntimeVerified:false,physicalGpuVerified:false,gameTextureLayerPathTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppTextureLayersUploadControlArchiveNegatives(r,prior,sites,priorSites){
 let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x)),at=(x,path)=>path.reduce((v,k)=>v[k],x);
 const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyArmAppTextureLayersUploadControlArchive(copy,prior,sites,priorSites)}catch(e){err=e}if(!err?.message.startsWith("ARM APP TEXTURE LAYERS UPLOAD CONTROL: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
 const walk=(v,path)=>{
  if(v===null||typeof v!=="object")return;
  if(Array.isArray(v)){trial(path,a=>a.push(null));for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}}
  else{trial(path,a=>a.unexpectedRawField=1);for(const k of Object.keys(v))trial(path,a=>delete a[k]);}
  for(const [k,x] of Object.entries(v)){if(x!==null&&typeof x==="object")walk(x,[...path,k]);else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});}
 };walk(r,[]);
 trial(["aggregate"],a=>{a.batch80BothExact=true;a.batch80ExactTextureLayersVerified=true;a.batch80DirectReadbackExact=true;});
 trial(["aggregate"],a=>{a.batch80UploadSamplingExact=false;a.batch80PostDirectSamplingExact=false;});
 trial(["aggregate"],a=>{a.batch75AcceptanceRemainsFalse=false;a.batch76ExactAcceptanceRemainsFalse=false;a.batch77ExactAcceptanceRemainsFalse=false;a.batch78ExactAcceptanceRemainsFalse=false;a.batch79ExactAcceptanceRemainsFalse=false;});
 trial(["aggregate"],a=>{a.translationCausationEstablished=true;a.fboTargetWriteRepairVerified=true;a.rootCauseEstablished=true;});
 trial(["aggregate"],a=>{a.packageIdentity.elfMachine=62;a.application.native.reused.machine=62;a.application.native.independent.machine=62;});
 trial(["aggregate"],a=>{a.installedArm64AbiSelected=false;a.installedX8664AbiSelected=true;});
 trial(["aggregate","batch80PerArmStageExact","reused"],a=>a.directReadbackExact=true);
 trial(["aggregate","application","native"],a=>{[a.reused,a.independent]=[a.independent,a.reused]});
 trial(["aggregate","application","native","independent"],a=>{a.read5Matches=256;a.read5Hash=3629234917;a.read5Palette0Matches=160;a.read5Palette1Matches=192;a.read5Palette2Matches=256;});
 trial(["aggregate","application","native","reused"],a=>{a.layerPatchClears=1;a.layerPatchUploads=0;});
 trial(["aggregate","application","native","reused"],a=>a.rawPixels=[255,0,0,255]);
 for(const change of [s=>s.arms.reverse(),s=>s.armPhaseSpan=33,s=>s.readbackEpochs.reverse(),s=>s.checks[35].expression="true",s=>s.checks.pop(),s=>s.patchMethod="glClear"]){
  const bad=clone(sites);change(bad);let err;try{verifyArmAppTextureLayersUploadControlArchive(r,prior,bad,priorSites)}catch(e){err=e}
  if(!err?.message.startsWith("ARM APP TEXTURE LAYERS UPLOAD CONTROL: "))throw Error("site mapping mutation accepted");rejected++;
 }
 return rejected;
}

const armAppTextureLayersUploadControlRecord=JSON.parse(readFileSync(new URL("./evidence/47663882204.json",import.meta.url),"utf8"));
const armAppTextureLayersUploadControlSites=JSON.parse(readFileSync(new URL("./evidence/batch80-diagnostic-sites.json",import.meta.url),"utf8"));
const armAppTextureLayersUploadControlArchive=verifyArmAppTextureLayersUploadControlArchive(armAppTextureLayersUploadControlRecord,x86AppTextureLayersUploadControlRecord,armAppTextureLayersUploadControlSites,x86AppTextureLayersUploadControlSites);
const armAppTextureLayersUploadControlNegatives=checkArmAppTextureLayersUploadControlArchiveNegatives(armAppTextureLayersUploadControlRecord,x86AppTextureLayersUploadControlRecord,armAppTextureLayersUploadControlSites,x86AppTextureLayersUploadControlSites);
// Batch 81: direct and blit layer read mismatch, final sampling exact; magenta candidate not proof of no-op.
function verifyX86AppTextureLayersBlitControlArchive(r,prior,sites,priorSites,armPrior){
 const assert=(ok,msg)=>{if(!ok)throw Error("X86 APP TEXTURE LAYERS BLIT CONTROL: "+msg)};
 const equal=(x,y,p)=>{
  if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
  assert(Array.isArray(x)===Array.isArray(y),p);
  const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
  for(const k of yk)equal(x[k],y[k],p+"."+k);
 };
 const clone=x=>JSON.parse(JSON.stringify(x)),run=47666037393,sourceRevision="18131ff12f72af985d0fdd4dac2fcdd17c459f0f";
 assert(prior.run===47661933528&&prior.aggregate.packageIdentity.elfMachine===62&&prior.aggregate.installedX8664AbiSelected===true&&prior.aggregate.batch79BothExact===false&&prior.aggregate.batch79UploadSamplingExact===true&&prior.aggregate.batch79DirectReadbackExact===false&&prior.aggregate.batch79PostDirectSamplingExact===true&&armPrior.run===47663882204&&armPrior.aggregate.installedArm64AbiSelected===true&&armPrior.aggregate.batch80BothExact===false&&armPrior.aggregate.batch80UploadSamplingExact===true&&armPrior.aggregate.batch80DirectReadbackExact===false&&armPrior.aggregate.batch80PostDirectSamplingExact===true,"prior narrow observations and failures preserved");
 const expectedSites=clone(priorSites);
 for(const k of ["patchLayer","patchRect","patchMethod"])delete expectedSites[k];
 Object.assign(expectedSites,{description:"Batch81 native x86_64 direct versus blit read; separate RGBA8 blit destination",readbackEpochs:["sample0_initial","sample1_initial","direct0","blit0","direct1","blit1","sample0_final","sample1_final"],blitRect:[0,0,8,8],blitFilter:"GL_NEAREST",comparisonPalette2:"unused patched palette retained solely as diagnostic comparator"});
 const checks={32:"textures[0]!=0&&textures[1]!=0&&textures[2]!=0&&textures[0]!=textures[1]&&textures[0]!=textures[2]&&textures[1]!=textures[2]&&fb[0]!=0&&fb[1]!=0&&fb[2]!=0&&fb[3]!=0&&fb[0]!=fb[1]&&fb[0]!=fb[2]&&fb[0]!=fb[3]&&fb[1]!=fb[2]&&fb[1]!=fb[3]&&fb[2]!=fb[3]",36:"s.v[F_LAYER_ATTACHMENTS]==0&&!glIsFramebuffer(fb[0])&&!glIsFramebuffer(fb[1])",44:"s.v[F_BLIT_TARGET_TEXTURES_CREATED]==1&&s.v[F_BLIT_TARGET_CHECKS]==5&&s.v[F_BLIT_SPLIT_BINDING_CHECKS]==4&&s.v[F_BLIT_TARGET_CLEARS]==2&&s.v[F_BLITS]==2&&s.v[F_BLIT_READBACKS]==2",48:"!glIsFramebuffer(fb[0])&&!glIsFramebuffer(fb[1])&&!glIsFramebuffer(fb[2])&&!glIsFramebuffer(fb[3])&&!glIsTexture(source)&&!glIsTexture(dest)&&!glIsTexture(blitDest)&&!glIsVertexArray(vao)&&!glIsProgram(program)&&!glIsShader(vert)&&!glIsShader(frag)",57:"(GLuint)get_int(GL_READ_FRAMEBUFFER_BINDING)==layerFbo&&(GLuint)get_int(GL_DRAW_FRAMEBUFFER_BINDING)==blitFbo&&layerFbo!=blitFbo&&source!=dest&&glIsFramebuffer(layerFbo)&&glIsFramebuffer(blitFbo)",58:"glCheckFramebufferStatus(GL_READ_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE&&get_int(GL_READ_BUFFER)==GL_COLOR_ATTACHMENT0&&target_attach_value(GL_READ_FRAMEBUFFER,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE)==GL_TEXTURE&&(GLuint)target_attach_value(GL_READ_FRAMEBUFFER,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME)==source&&target_attach_value(GL_READ_FRAMEBUFFER,GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LEVEL)==0&&target_attach_value(GL_READ_FRAMEBUFFER,GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LAYER)==layer",59:"glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE&&get_int(GL_DRAW_BUFFER0)==GL_COLOR_ATTACHMENT0&&get_int(GL_SAMPLE_BUFFERS)==0&&target_attach_value(GL_DRAW_FRAMEBUFFER,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE)==GL_TEXTURE&&(GLuint)target_attach_value(GL_DRAW_FRAMEBUFFER,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME)==dest&&target_attach_value(GL_DRAW_FRAMEBUFFER,GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LEVEL)==0",60:"get_int(GL_TEXTURE_BINDING_2D_ARRAY)==0&&get_int(GL_TEXTURE_BINDING_2D)==0&&glIsEnabled(GL_SCISSOR_TEST)==GL_FALSE&&glIsEnabled(GL_DITHER)==GL_FALSE&&glIsEnabled(GL_BLEND)==GL_FALSE"};
 for(const [id,expression] of Object.entries(checks))expectedSites.checks[+id-1]={id:+id,expression};
 equal(sites,expectedSites,"source map");
 const expected=clone(prior),a=expected.aggregate;
 Object.assign(expected,{run,job:146134098842,sourceRevision});
 for(const k of Object.keys(a).filter(k=>k.startsWith("batch79")))delete a[k];
 const stage={initialSamplingExact:true,directReadbackExact:false,blitReadbackExact:false,postBlitSamplingExact:true};
 Object.assign(a,{run:String(run),sourceRevision,evidenceKind:"owned_single_x86_64_app_native_x86_64_texture_layers_blit_control",nativeSelectiveLayerUpdateVerified:false,batch81ReusedExact:false,batch81IndependentExact:false,batch81BothExact:false,batch79ExactAcceptanceRemainsFalse:true,batch80ExactAcceptanceRemainsFalse:true,batch81InitialSamplingExact:true,batch81DirectReadbackExact:false,batch81BlitReadbackExact:false,batch81PostBlitSamplingExact:true,batch81PerArmStageExact:{reused:{...stage},independent:{...stage}},batch81ExactTextureLayersVerified:false,outcome:"native_x86_64_texture_layer_blit_control_completed_pixel_mismatch"});
 Object.assign(a.packageIdentity,{librarySha256:"705dbd076ff1e83d4430a72d4d44f43cb9157f68ef2283c5827a60fb6c66eeb1",apkSha256:"557119dedce0076e42760929bedc3141b577ab90d35578d4360b50ff5c03fc70"});
 const pixels=e=>Array.from({length:256},(_,i)=>{const x=Math.floor(i/4)%8,y=Math.floor(i/32),k=i%4;return (e===0?(x<4?[255,0,0,255]:[0,255,0,255]):e===2&&x>=4?[255,255,0,255]:y<4?[0,0,255,255]:[255,255,255,255])[k]});
 const hash=b=>b.reduce((h,x)=>Math.imul(h^x,16777619)>>>0,2166136261),same=(x,y)=>x.filter((v,i)=>v===y[i]).length;
 const palettes=[0,1,2].map(pixels),magenta=Array.from({length:256},(_,i)=>[255,0,255,255][i%4]),epochs=[0,1,0,0,1,1,0,1];
 const matrix=[[256,128,160],[128,256,192],[256,128,160],[128,192,160],[256,128,160],[128,192,160],[256,128,160],[128,256,192]];
 const hashes=[518825605,3605143557,518825605,3640637381,518825605,3640637381,518825605,3605143557],matches=epochs.map((p,i)=>matrix[i][p]);
 equal(palettes.map(hash),[518825605,3605143557,3629234917],"independent intended palette hashes");
 equal(matches,[256,256,256,128,128,192,256,256],"observed intended matches");
 for(let i=0;i<8;i++)for(let p=0;p<3;p++)if(matrix[i][p]===256){equal(matrix[i],palettes.map(q=>same(palettes[p],q)),"exact palette row");assert(hashes[i]===hash(palettes[p]),"exact palette hash");}
 equal(palettes.map(p=>same(magenta,p)),matrix[3],"magenta clear candidate consistency only");assert(hash(magenta)===hashes[3],"magenta candidate hash consistency only");
 const pairKeys=["sample0DirectMatches","sample1DirectMatches","sample0BlitMatches","sample1BlitMatches","direct0BlitMatches","direct1BlitMatches","sample0BeforeAfterMatches","sample1BeforeAfterMatches"],pairMatches=[256,128,128,192,128,128,256,256];
 const candidateRows=[palettes[0],palettes[1],palettes[0],magenta,palettes[0],magenta,palettes[0],palettes[1]],pairIndices=[[0,2],[1,4],[0,3],[1,5],[2,3],[4,5],[0,6],[1,7]];
 equal(pairIndices.map(([x,y])=>same(candidateRows[x],candidateRows[y])),pairMatches,"candidate pair consistency only");
 for(const arm of ["reused","independent"]){
  const n=a.application.native[arm];
  for(const k of ["layerPatchUploads","patchedLayer","patchedPixels","patchLeftBytesIdentical","patchUploadedBytes","noLayerFboBeforePatchVerified","sample0BeforeAfterPatchMatches","sample1BeforeAfterPatchMatches","sample0AfterPatchDirectMatches","sample1AfterPatchDirectMatches","sample0BeforeAfterDirectMatches","sample1BeforeAfterDirectMatches","direct0FinalSampleMatches","direct1FinalSampleMatches"])delete n[k];
  Object.assign(n,{framebufferNamesGenerated:4,layerAttachments:2,layerTargetChecks:4,targetAttachmentChecks:9,samplerBindingsVerified:4,samplerDraws:4,samplerTargetClears:4,layerReadbacks:2,samplerReadbacks:4,glObjectsDeleted:11,blitTargetTexturesCreated:1,blitTargetChecks:5,blitSplitBindingChecks:4,blitTargetClears:2,blits:2,blitReadbacks:2,noLayerFboBeforeInitialSamplingVerified:1});
  for(let i=0;i<8;i++){n["read"+i+"Matches"]=matches[i];n["read"+i+"Hash"]=hashes[i];for(let p=0;p<3;p++)n["read"+i+"Palette"+p+"Matches"]=matrix[i][p];n["read"+i+"SentinelBytes"]=0;n[pairKeys[i]]=pairMatches[i];}
  assert(Object.keys(n).length===109&&n.totalByteComparisons===2048,"native schema and accounting");
 }
 for(const k of ["prepatchSamplerBothLayersRequired","uploadSamplingDirectAndPostDirectSeparated","noLayerFboBeforePatchRequired"])delete expected.oracleSelfTest[k];
 Object.assign(expected.oracleSelfTest,{negativeControlsRejected:632,initialSamplerBothLayersRequired:true,samplingDirectBlitAndFinalSamplingSeparated:true,distinctBlitReadDrawTargetGuardsRequired:true});
 equal(r,expected,"record");
 return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:62,installedX8664AbiSelected:true,checkpointCount:71,eventsPerArm:33,readbacksPerArm:8,totalByteComparisons:4096,expectedPaletteMatchesPerArm:matches,paletteMatchMatrixPerArm:matrix,epochHashesPerArm:hashes,pairMatchesPerArm:pairMatches,initialSamplingExact:true,directReadbackExact:false,blitReadbackExact:false,postBlitSamplingExact:true,directLayer1ReturnsLayer0Exactly:true,blitBothLayersSameObservedHashAndPaletteCounts:true,blitMagentaPreclearCandidateConsistent:true,blitDestinationPreclearIndependentlyReadBeforeBlit:false,blitNoOpProven:false,observedSamplingUnchangedAfterDirectAndBlit:true,allOperationGuardsCompleted:true,retirementVerified:true,diagnosticCompleted:true,batch81BothExact:false,batch75AcceptanceRemainsFalse:true,batch76ExactAcceptanceRemainsFalse:true,batch77ExactAcceptanceRemainsFalse:true,batch78ExactAcceptanceRemainsFalse:true,batch79ExactAcceptanceRemainsFalse:true,batch80ExactAcceptanceRemainsFalse:true,fboTargetWriteRepairVerified:false,translationCausationEstablished:false,rootCauseEstablished:false,nativeArm64RuntimeVerified:false,physicalGpuVerified:false,gameTextureLayerPathTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkX86AppTextureLayersBlitControlArchiveNegatives(r,prior,sites,priorSites,armPrior){
 let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x)),at=(x,path)=>path.reduce((v,k)=>v[k],x);
 const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyX86AppTextureLayersBlitControlArchive(copy,prior,sites,priorSites,armPrior)}catch(e){err=e}if(!err?.message.startsWith("X86 APP TEXTURE LAYERS BLIT CONTROL: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
 const walk=(v,path)=>{
  if(v===null||typeof v!=="object")return;
  if(Array.isArray(v)){trial(path,a=>a.push(null));for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}}
  else{trial(path,a=>a.unexpectedRawField=1);for(const k of Object.keys(v))trial(path,a=>delete a[k]);}
  for(const [k,x] of Object.entries(v)){if(x!==null&&typeof x==="object")walk(x,[...path,k]);else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});}
 };walk(r,[]);
 trial(["aggregate"],a=>{a.batch81BothExact=true;a.batch81ExactTextureLayersVerified=true;a.batch81DirectReadbackExact=true;a.batch81BlitReadbackExact=true;});
 trial(["aggregate"],a=>{a.batch81InitialSamplingExact=false;a.batch81PostBlitSamplingExact=false;});
 trial(["aggregate"],a=>{a.batch79ExactAcceptanceRemainsFalse=false;a.batch80ExactAcceptanceRemainsFalse=false;});
 trial(["aggregate"],a=>{a.blitNoOpProven=true;a.rootCauseEstablished=true;});
 trial(["aggregate","batch81PerArmStageExact","reused"],a=>a.blitReadbackExact=true);
 trial(["aggregate","application","native"],a=>{[a.reused,a.independent]=[a.independent,a.reused]});
 trial(["aggregate","application","native","independent"],a=>{a.read3Matches=256;a.read3Hash=518825605;a.read3Palette0Matches=256;a.read3Palette1Matches=128;a.read3Palette2Matches=160;});
 trial(["aggregate","application","native","reused"],a=>{a.blitSplitBindingChecks=0;a.blits=0;});
 trial(["aggregate","application","native","reused"],a=>a.rawPixels=[255,0,255,255]);
 for(const change of [s=>s.arms.reverse(),s=>s.armPhaseSpan=33,s=>s.readbackEpochs.reverse(),s=>s.checks[57].expression="true",s=>s.checks.pop(),s=>s.blitFilter="GL_LINEAR"]){
  const bad=clone(sites);change(bad);let err;try{verifyX86AppTextureLayersBlitControlArchive(r,prior,bad,priorSites,armPrior)}catch(e){err=e}
  if(!err?.message.startsWith("X86 APP TEXTURE LAYERS BLIT CONTROL: "))throw Error("site mapping mutation accepted");rejected++;
 }
 return rejected;
}

const x86AppTextureLayersBlitControlRecord=JSON.parse(readFileSync(new URL("./evidence/47666037393.json",import.meta.url),"utf8"));
const x86AppTextureLayersBlitControlSites=JSON.parse(readFileSync(new URL("./evidence/batch81-diagnostic-sites.json",import.meta.url),"utf8"));
const x86AppTextureLayersBlitControlArchive=verifyX86AppTextureLayersBlitControlArchive(x86AppTextureLayersBlitControlRecord,x86AppTextureLayersUploadControlRecord,x86AppTextureLayersBlitControlSites,x86AppTextureLayersUploadControlSites,armAppTextureLayersUploadControlRecord);
const x86AppTextureLayersBlitControlNegatives=checkX86AppTextureLayersBlitControlArchiveNegatives(x86AppTextureLayersBlitControlRecord,x86AppTextureLayersUploadControlRecord,x86AppTextureLayersBlitControlSites,x86AppTextureLayersUploadControlSites,armAppTextureLayersUploadControlRecord);
// Batch 82: exact 2D blit positive control; measured array blit destination unchanged.
function verifyX86AppTextureLayersBlitSourceControlArchive(r,prior,sites,priorSites){
 const assert=(ok,msg)=>{if(!ok)throw Error("X86 APP TEXTURE LAYERS BLIT SOURCE CONTROL: "+msg)};
 const equal=(x,y,p)=>{
  if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
  assert(Array.isArray(x)===Array.isArray(y),p);
  const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
  for(const k of yk)equal(x[k],y[k],p+"."+k);
 };
 const clone=x=>JSON.parse(JSON.stringify(x)),run=47668150908,sourceRevision="3dde18df7489c44954638be4b87d5874bbb3fe64";
 assert(prior.run===47666037393&&prior.aggregate.packageIdentity.elfMachine===62&&prior.aggregate.installedX8664AbiSelected===true&&prior.aggregate.batch81BothExact===false&&prior.aggregate.batch81InitialSamplingExact===true&&prior.aggregate.batch81DirectReadbackExact===false&&prior.aggregate.batch81BlitReadbackExact===false&&prior.aggregate.batch81PostBlitSamplingExact===true,"prior diagnostic and mismatch preserved");
 const expectedSites=clone(priorSites);
 delete expectedSites.comparisonPalette2;
 const epochs=[[0,2,0,0,3,0,0,0],[1,3,1,1,2,1,1,1]];
 Object.assign(expectedSites,{description:"Batch82 native x86_64 2D versus array blit source; measured crossed destination preclear colors",readbackEpochs:["sample2D_initial","preclear2D","blit2D","directArray","preclearArray","blitArray","source2D_retained","sample_final"],arms:["layer0","layer1"],palette2:"magenta RGBA(255,0,255,255)",palette3:"cyan RGBA(0,255,255,255)",expectedPaletteEpochsByArm:epochs});
 const checks={12:"readIndex>=0&&readIndex<8&&epoch>=0&&epoch<4",43:"s.v[F_LAYER_ATTACHMENTS]==1&&s.v[F_LAYER_TARGET_CHECKS]==2",44:"s.v[F_BLIT_TARGET_TEXTURES_CREATED]==1&&s.v[F_BLIT_TARGET_CHECKS]==7&&s.v[F_BLIT_SPLIT_BINDING_CHECKS]==4&&s.v[F_BLIT_TARGET_CLEARS]==2&&s.v[F_BLITS]==2&&s.v[F_BLIT_READBACKS]==2&&s.v[F_BLIT_PRECLEAR_READBACKS]==2&&s.v[F_BLIT_2D_CALLS]==1&&s.v[F_BLIT_ARRAY_CALLS]==1&&s.v[F_SOURCE_2D_READBACKS]==1",56:"arm==0||arm==1",58:"glCheckFramebufferStatus(GL_READ_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE&&get_int(GL_READ_BUFFER)==GL_COLOR_ATTACHMENT0&&target_attach_value(GL_READ_FRAMEBUFFER,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE)==GL_TEXTURE&&(GLuint)target_attach_value(GL_READ_FRAMEBUFFER,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME)==source&&target_attach_value(GL_READ_FRAMEBUFFER,GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LEVEL)==0&&(layer<0||target_attach_value(GL_READ_FRAMEBUFFER,GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LAYER)==layer)",61:"epoch==2||epoch==3",62:"layer==-1||layer==0||layer==1",63:"s.v[F_LAYER_ATTACHMENTS]==0&&!glIsFramebuffer(fb[0])&&!glIsFramebuffer(fb[1])"};
 for(const [id,expression] of Object.entries(checks))expectedSites.checks[+id-1]={id:+id,expression};
 equal(sites,expectedSites,"source map");
 const expected=clone(prior),a=expected.aggregate;
 Object.assign(expected,{run,job:146140785167,sourceRevision});
 for(const k of Object.keys(a).filter(k=>k.startsWith("batch81")))delete a[k];
 const stage={source2DExact:true,directArrayExact:true,preclearsExact:true,blit2DExact:true,blitArrayExact:false,postBlitSamplingExact:true};
 Object.assign(a,{run:String(run),sourceRevision,evidenceKind:"owned_single_x86_64_app_native_x86_64_texture_layers_blit_source_control",batch82Layer0Exact:false,batch82Layer1Exact:false,batch82BothExact:false,batch81ExactAcceptanceRemainsFalse:true,batch82Source2DExact:true,batch82DirectArrayExact:false,batch82PreclearsExact:true,batch82Blit2DExact:true,batch82BlitArrayExact:false,batch82PostBlitSamplingExact:true,batch82PerArmStageExact:{layer0:{...stage},layer1:{...stage,directArrayExact:false}},batch82ExactTextureLayersVerified:false,outcome:"native_x86_64_texture_layer_blit_source_control_completed_pixel_mismatch"});
 Object.assign(a.packageIdentity,{librarySha256:"e6161236425fd5a2da94d4c6b29db80ccf2bc28773bb0f7b5b6c2f07b9c59618",apkSha256:"04cf1396ba4efce1a81e6a9ba4f20aef154a0a4dc655ee7d61e8ca93b0ce5af1"});
 const pixels=e=>Array.from({length:256},(_,i)=>{const x=Math.floor(i/4)%8,y=Math.floor(i/32),k=i%4;return (e===0?(x<4?[255,0,0,255]:[0,255,0,255]):e===1?(y<4?[0,0,255,255]:[255,255,255,255]):e===2?[255,0,255,255]:[0,255,255,255])[k]});
 const hash=b=>b.reduce((h,x)=>Math.imul(h^x,16777619)>>>0,2166136261),same=(x,y)=>x.filter((v,i)=>v===y[i]).length;
 const palettes=[0,1,2,3].map(pixels);
 equal(palettes.map(hash),[518825605,3605143557,3640637381,3389604805],"independent palette hashes");
 const actualEpochs=[[0,2,0,0,3,3,0,0],[1,3,1,0,2,2,1,1]];
 const pairKeys=["source2DToBlitMatches","preclear2DToBlitMatches","sampleToDirectArrayMatches","sampleToArrayBlitMatches","preclearArrayToBlitMatches","directArrayToBlitMatches","source2DBeforeAfterMatches","sampleBeforeAfterMatches"],pairIndices=[[0,2],[1,2],[0,3],[0,5],[4,5],[3,5],[0,6],[0,7]];
 const rows={},hashes={},matches={},pairs={},changed={};
 const inherited=a.application.native; a.application.native={};
 for(let arm=0;arm<2;arm++){
  const name="layer"+arm,n=clone(inherited[arm===0?"reused":"independent"]),obs=actualEpochs[arm].map(p=>palettes[p]);
  for(const k of ["sample0DirectMatches","sample1DirectMatches","sample0BlitMatches","sample1BlitMatches","direct0BlitMatches","direct1BlitMatches","sample0BeforeAfterMatches","sample1BeforeAfterMatches"])delete n[k];
  Object.assign(n,{layerAttachments:1,layerTargetChecks:2,targetAttachmentChecks:6,samplerBindingsVerified:2,samplerDraws:2,samplerTargetClears:2,layerReadbacks:1,samplerReadbacks:2,blitTargetChecks:7,blitPreclearReadbacks:2,source2DReadbacks:1,blit2DCalls:1,blitArrayCalls:1,noLayerFboBefore2DControlVerified:1});
  rows[name]=obs.map(b=>palettes.map(p=>same(b,p)));hashes[name]=obs.map(hash);matches[name]=epochs[arm].map((p,i)=>rows[name][i][p]);pairs[name]=pairIndices.map(([x,y])=>same(obs[x],obs[y]));
  equal(matches[name],arm===0?[256,256,256,256,256,128,256,256]:[256,256,256,128,256,192,256,256],"intended counts "+name);
  equal(pairs[name],arm===0?[256,128,256,128,256,128,256,256]:[256,192,128,192,256,128,256,256],"actual pair counts "+name);
  for(let i=0;i<8;i++){n["read"+i+"Matches"]=matches[name][i];n["read"+i+"Hash"]=hashes[name][i];for(let p=0;p<4;p++)n["read"+i+"Palette"+p+"Matches"]=rows[name][i][p];n["read"+i+"SentinelBytes"]=0;n[pairKeys[i]]=pairs[name][i];}
  n.blit2DChangedBytes=256-pairs[name][1];n.blitArrayChangedBytes=256-pairs[name][4];changed[name]={blit2D:n.blit2DChangedBytes,blitArray:n.blitArrayChangedBytes};
  assert(n.blit2DChangedBytes===(arm===0?128:64)&&n.blitArrayChangedBytes===0&&n.preclearArrayToBlitMatches===256,"measured before/after "+name);
  assert(Object.keys(n).length===124&&n.totalByteComparisons===2048,"native schema and accounting");
  a.application.native[name]=n;
 }
 for(const k of ["initialSamplerBothLayersRequired","samplingDirectBlitAndFinalSamplingSeparated"])delete expected.oracleSelfTest[k];
 Object.assign(expected.oracleSelfTest,{negativeControlsRejected:706,bothLayerControlsRequired:true,source2DDirectArrayBlitAndFinalSamplingSeparated:true,measuredPreclearAndChangedBytesRequired:true});
 equal(r,expected,"record");
 return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:62,installedX8664AbiSelected:true,checkpointCount:71,eventsPerArm:33,readbacksPerArm:8,totalByteComparisons:4096,expectedPaletteMatchesByArm:matches,paletteMatchMatrixByArm:rows,epochHashesByArm:hashes,pairMatchesByArm:pairs,changedBytesByArm:changed,source2DExact:true,directArrayExact:false,preclearsExact:true,blit2DExact:true,blitArrayExact:false,postBlitSamplingExact:true,directLayer1ReturnsLayer0Exactly:true,measuredArrayBlitDestinationUnchangedInBothArms:true,allOperationGuardsCompleted:true,retirementVerified:true,diagnosticCompleted:true,batch82BothExact:false,batch75AcceptanceRemainsFalse:true,batch76ExactAcceptanceRemainsFalse:true,batch77ExactAcceptanceRemainsFalse:true,batch78ExactAcceptanceRemainsFalse:true,batch79ExactAcceptanceRemainsFalse:true,batch80ExactAcceptanceRemainsFalse:true,batch81ExactAcceptanceRemainsFalse:true,fboTargetWriteRepairVerified:false,translationCausationEstablished:false,rootCauseEstablished:false,nativeArm64RuntimeVerified:false,physicalGpuVerified:false,gameTextureLayerPathTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkX86AppTextureLayersBlitSourceControlArchiveNegatives(r,prior,sites,priorSites){
 let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x)),at=(x,path)=>path.reduce((v,k)=>v[k],x);
 const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyX86AppTextureLayersBlitSourceControlArchive(copy,prior,sites,priorSites)}catch(e){err=e}if(!err?.message.startsWith("X86 APP TEXTURE LAYERS BLIT SOURCE CONTROL: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
 const walk=(v,path)=>{
  if(v===null||typeof v!=="object")return;
  if(Array.isArray(v)){trial(path,a=>a.push(null));for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}}
  else{trial(path,a=>a.unexpectedRawField=1);for(const k of Object.keys(v))trial(path,a=>delete a[k]);}
  for(const [k,x] of Object.entries(v)){if(x!==null&&typeof x==="object")walk(x,[...path,k]);else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});}
 };walk(r,[]);
 trial(["aggregate"],a=>{a.batch82BothExact=true;a.batch82ExactTextureLayersVerified=true;a.batch82DirectArrayExact=true;a.batch82BlitArrayExact=true;});
 trial(["aggregate"],a=>{a.batch82Blit2DExact=false;a.batch82PreclearsExact=false;});
 trial(["aggregate"],a=>{a.batch81ExactAcceptanceRemainsFalse=false;a.batch80ExactAcceptanceRemainsFalse=false;});
 trial(["aggregate"],a=>{a.rootCauseEstablished=true;a.translationCausationEstablished=true;});
 trial(["aggregate","batch82PerArmStageExact","layer0"],a=>a.blitArrayExact=true);
 trial(["aggregate","application","native"],a=>{[a.layer0,a.layer1]=[a.layer1,a.layer0]});
 trial(["aggregate","application","native","layer0"],a=>{a.blitArrayChangedBytes=128;a.preclearArrayToBlitMatches=128;});
 trial(["aggregate","application","native","layer1"],a=>{a.blitPreclearReadbacks=0;a.noLayerFboBefore2DControlVerified=0;});
 trial(["aggregate","application","native","layer0"],a=>a.rawPixels=[0,255,255,255]);
 for(const change of [s=>s.arms.reverse(),s=>s.armPhaseSpan=33,s=>s.readbackEpochs.reverse(),s=>s.checks[57].expression="true",s=>s.checks.pop(),s=>s.blitFilter="GL_LINEAR",s=>s.expectedPaletteEpochsByArm[1][1]=2]){
  const bad=clone(sites);change(bad);let err;try{verifyX86AppTextureLayersBlitSourceControlArchive(r,prior,bad,priorSites)}catch(e){err=e}
  if(!err?.message.startsWith("X86 APP TEXTURE LAYERS BLIT SOURCE CONTROL: "))throw Error("site mapping mutation accepted");rejected++;
 }
 return rejected;
}

const x86AppTextureLayersBlitSourceControlRecord=JSON.parse(readFileSync(new URL("./evidence/47668150908.json",import.meta.url),"utf8"));
const x86AppTextureLayersBlitSourceControlSites=JSON.parse(readFileSync(new URL("./evidence/batch82-diagnostic-sites.json",import.meta.url),"utf8"));
const x86AppTextureLayersBlitSourceControlArchive=verifyX86AppTextureLayersBlitSourceControlArchive(x86AppTextureLayersBlitSourceControlRecord,x86AppTextureLayersBlitControlRecord,x86AppTextureLayersBlitSourceControlSites,x86AppTextureLayersBlitControlSites);
const x86AppTextureLayersBlitSourceControlNegatives=checkX86AppTextureLayersBlitSourceControlArchiveNegatives(x86AppTextureLayersBlitSourceControlRecord,x86AppTextureLayersBlitControlRecord,x86AppTextureLayersBlitSourceControlSites,x86AppTextureLayersBlitControlSites);
// Batch 83: reversed source order, same exact 2D blit and measured unchanged array destination.
function verifyX86AppTextureLayersBlitOrderControlArchive(r,prior,sites,priorSites){
 const assert=(ok,msg)=>{if(!ok)throw Error("X86 APP TEXTURE LAYERS BLIT ORDER CONTROL: "+msg)};
 const equal=(x,y,p)=>{
  if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
  assert(Array.isArray(x)===Array.isArray(y),p);
  const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
  for(const k of yk)equal(x[k],y[k],p+"."+k);
 };
 const clone=x=>JSON.parse(JSON.stringify(x)),run=47670074374,sourceRevision="0d469657b9b3d6547f0ae79e9e970531cbc8e83f";
 assert(prior.run===47668150908&&prior.aggregate.packageIdentity.elfMachine===62&&prior.aggregate.installedX8664AbiSelected===true&&prior.aggregate.batch82BothExact===false&&prior.aggregate.batch82Source2DExact===true&&prior.aggregate.batch82DirectArrayExact===false&&prior.aggregate.batch82PreclearsExact===true&&prior.aggregate.batch82Blit2DExact===true&&prior.aggregate.batch82BlitArrayExact===false&&prior.aggregate.batch82PostBlitSamplingExact===true,"prior narrow acceptance and failures preserved");
 const expectedSites=clone(priorSites),epochs=[[0,0,3,0,0,2,0,0,0],[1,1,2,1,1,3,1,1,1]];
 Object.assign(expectedSites,{description:"Batch83 native x86_64 array-first then 2D blit; crossed measured preclears and source retention",readbackEpochs:["sample2D_initial","directArray","preclearArray","blitArray","source2D_before2DBlit","preclear2D","blit2D","source2D_after2DBlit","sample_final"],expectedPaletteEpochsByArm:epochs});
 const checks={12:"readIndex>=0&&readIndex<9&&epoch>=0&&epoch<4",44:"s.v[F_BLIT_TARGET_TEXTURES_CREATED]==1&&s.v[F_BLIT_TARGET_CHECKS]==7&&s.v[F_BLIT_SPLIT_BINDING_CHECKS]==4&&s.v[F_BLIT_TARGET_CLEARS]==2&&s.v[F_BLITS]==2&&s.v[F_BLIT_READBACKS]==2&&s.v[F_BLIT_PRECLEAR_READBACKS]==2&&s.v[F_BLIT_2D_CALLS]==1&&s.v[F_BLIT_ARRAY_CALLS]==1&&s.v[F_SOURCE_2D_READBACKS]==2",46:"s.v[F_TOTAL_BYTE_COMPARISONS]==2304",63:"s.v[F_LAYER_ATTACHMENTS]==1&&s.v[F_BLIT_ARRAY_CALLS]==1&&s.v[F_BLIT_2D_CALLS]==0&&s.v[F_SOURCE_2D_READBACKS]==1&&glIsFramebuffer(layerFbo)"};
 for(const [id,expression] of Object.entries(checks))expectedSites.checks[+id-1]={id:+id,expression};
 equal(sites,expectedSites,"source map");
 const expected=clone(prior),a=expected.aggregate;
 Object.assign(expected,{run,job:146146901467,sourceRevision});
 for(const k of Object.keys(a).filter(k=>k.startsWith("batch82"))){a[k.replace("batch82","batch83")]=a[k];delete a[k];}
 Object.assign(a,{run:String(run),sourceRevision,evidenceKind:"owned_single_x86_64_app_native_x86_64_texture_layers_blit_order_control",batch82ExactAcceptanceRemainsFalse:true,outcome:"native_x86_64_texture_layer_blit_order_control_completed_pixel_mismatch"});
 Object.assign(a.packageIdentity,{librarySha256:"6ba558fa9d948a57a83917328b0061b418492f258d70b74af4e38dd5ce68602c",apkSha256:"7f1382cd6f1fec021b1b914b929ed560af6e2f30abd13815257bc248ad21640c"});
 const pixels=e=>Array.from({length:256},(_,i)=>{const x=Math.floor(i/4)%8,y=Math.floor(i/32),k=i%4;return (e===0?(x<4?[255,0,0,255]:[0,255,0,255]):e===1?(y<4?[0,0,255,255]:[255,255,255,255]):e===2?[255,0,255,255]:[0,255,255,255])[k]});
 const hash=b=>b.reduce((h,x)=>Math.imul(h^x,16777619)>>>0,2166136261),same=(x,y)=>x.filter((v,i)=>v===y[i]).length,palettes=[0,1,2,3].map(pixels);
 equal(palettes.map(hash),[518825605,3605143557,3640637381,3389604805],"independent palette hashes");
 const actualEpochs=[[0,0,3,3,0,2,0,0,0],[1,0,2,2,1,3,1,1,1]],oldIndices=[0,3,4,5,0,1,2,6,7];
 const pairKeys=["source2DToBlitMatches","preclear2DToBlitMatches","sampleToDirectArrayMatches","sampleToArrayBlitMatches","preclearArrayToBlitMatches","directArrayToBlitMatches","source2DBeforeAfterMatches","sampleBeforeAfterMatches","source2DBeforeAfter2DBlitMatches"],pairIndices=[[4,6],[5,6],[0,1],[0,3],[2,3],[1,3],[0,7],[0,8],[4,7]];
 const rows={},hashes={},matches={},pairs={},changed={};
 for(let arm=0;arm<2;arm++){
  const name="layer"+arm,n=a.application.native[name],old=prior.aggregate.application.native[name],obs=actualEpochs[arm].map(p=>palettes[p]);
  delete n.noLayerFboBefore2DControlVerified;
  Object.assign(n,{targetAttachmentChecks:7,source2DReadbacks:2,totalByteComparisons:2304,layerFboAndArrayBlitBefore2DVerified:1});
  rows[name]=obs.map(b=>palettes.map(p=>same(b,p)));hashes[name]=obs.map(hash);matches[name]=epochs[arm].map((p,i)=>rows[name][i][p]);pairs[name]=pairIndices.map(([x,y])=>same(obs[x],obs[y]));
  equal(matches[name],arm===0?[256,256,256,128,256,256,256,256,256]:[256,128,256,192,256,256,256,256,256],"intended counts "+name);
  equal(pairs[name],arm===0?[256,128,256,128,256,128,256,256,256]:[256,192,128,192,256,128,256,256,256],"observed pair counts "+name);
  for(let i=0;i<9;i++){
   const oldIndex=oldIndices[i];
   n["read"+i+"Matches"]=matches[name][i];n["read"+i+"Hash"]=hashes[name][i];n["read"+i+"SentinelBytes"]=0;
   for(let p=0;p<4;p++){n["read"+i+"Palette"+p+"Matches"]=rows[name][i][p];assert(rows[name][i][p]===old["read"+oldIndex+"Palette"+p+"Matches"],"same reordered prior palette counts");}
   assert(hashes[name][i]===old["read"+oldIndex+"Hash"]&&matches[name][i]===old["read"+oldIndex+"Matches"],"same reordered prior observed hash/count");
   n[pairKeys[i]]=pairs[name][i];if(i<8)assert(pairs[name][i]===old[pairKeys[i]],"same prior semantic pair count");
  }
  n.blit2DChangedBytes=256-pairs[name][1];n.blitArrayChangedBytes=256-pairs[name][4];changed[name]={blit2D:n.blit2DChangedBytes,blitArray:n.blitArrayChangedBytes};
  assert(n.blit2DChangedBytes===(arm===0?128:64)&&n.blitArrayChangedBytes===0&&n.preclearArrayToBlitMatches===256&&n.source2DBeforeAfter2DBlitMatches===256,"measured before/after and source retention "+name);
  assert(Object.keys(n).length===132&&n.totalByteComparisons===2304,"native schema and accounting");
 }
 Object.assign(expected.oracleSelfTest,{negativeControlsRejected:740,arrayFirstAndSource2DBeforeAfterRequired:true});
 equal(r,expected,"record");
 return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:62,installedX8664AbiSelected:true,checkpointCount:71,eventsPerArm:33,readbacksPerArm:9,totalByteComparisons:4608,expectedPaletteMatchesByArm:matches,paletteMatchMatrixByArm:rows,epochHashesByArm:hashes,pairMatchesByArm:pairs,changedBytesByArm:changed,source2DExact:true,directArrayExact:false,preclearsExact:true,blit2DExact:true,blitArrayExact:false,postBlitSamplingExact:true,measuredArrayBlitDestinationUnchangedInBothArms:true,measured2DSourceRetainedBeforeAndAfter2DBlit:true,priorArrayBlitBefore2DVerified:true,sameObservedSourceSpecificResultsWithReversedOrder:true,allOperationGuardsCompleted:true,retirementVerified:true,diagnosticCompleted:true,batch83BothExact:false,batch75AcceptanceRemainsFalse:true,batch76ExactAcceptanceRemainsFalse:true,batch77ExactAcceptanceRemainsFalse:true,batch78ExactAcceptanceRemainsFalse:true,batch79ExactAcceptanceRemainsFalse:true,batch80ExactAcceptanceRemainsFalse:true,batch81ExactAcceptanceRemainsFalse:true,batch82ExactAcceptanceRemainsFalse:true,fboTargetWriteRepairVerified:false,translationCausationEstablished:false,rootCauseEstablished:false,nativeArm64RuntimeVerified:false,physicalGpuVerified:false,gameTextureLayerPathTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkX86AppTextureLayersBlitOrderControlArchiveNegatives(r,prior,sites,priorSites){
 let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x)),at=(x,path)=>path.reduce((v,k)=>v[k],x);
 const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyX86AppTextureLayersBlitOrderControlArchive(copy,prior,sites,priorSites)}catch(e){err=e}if(!err?.message.startsWith("X86 APP TEXTURE LAYERS BLIT ORDER CONTROL: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
 const walk=(v,path)=>{
  if(v===null||typeof v!=="object")return;
  if(Array.isArray(v)){trial(path,a=>a.push(null));for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}}
  else{trial(path,a=>a.unexpectedRawField=1);for(const k of Object.keys(v))trial(path,a=>delete a[k]);}
  for(const [k,x] of Object.entries(v)){if(x!==null&&typeof x==="object")walk(x,[...path,k]);else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});}
 };walk(r,[]);
 trial(["aggregate"],a=>{a.batch83BothExact=true;a.batch83ExactTextureLayersVerified=true;a.batch83DirectArrayExact=true;a.batch83BlitArrayExact=true;});
 trial(["aggregate"],a=>{a.batch83Blit2DExact=false;a.batch83PreclearsExact=false;});
 trial(["aggregate"],a=>{a.batch82ExactAcceptanceRemainsFalse=false;a.batch81ExactAcceptanceRemainsFalse=false;});
 trial(["aggregate"],a=>{a.rootCauseEstablished=true;a.translationCausationEstablished=true;});
 trial(["aggregate","batch83PerArmStageExact","layer0"],a=>a.blitArrayExact=true);
 trial(["aggregate","application","native"],a=>{[a.layer0,a.layer1]=[a.layer1,a.layer0]});
 trial(["aggregate","application","native","layer0"],a=>{a.blitArrayChangedBytes=128;a.preclearArrayToBlitMatches=128;});
 trial(["aggregate","application","native","layer1"],a=>{a.source2DReadbacks=1;a.layerFboAndArrayBlitBefore2DVerified=0;});
 trial(["aggregate","application","native","layer0"],a=>{a.source2DBeforeAfter2DBlitMatches=255;a.read7Matches=255;});
 trial(["aggregate","application","native","layer1"],a=>a.rawPixels=[255,0,255,255]);
 for(const change of [s=>s.arms.reverse(),s=>s.armPhaseSpan=33,s=>s.readbackEpochs.reverse(),s=>s.checks[62].expression="true",s=>s.checks.pop(),s=>s.blitFilter="GL_LINEAR",s=>s.expectedPaletteEpochsByArm[1][2]=3]){
  const bad=clone(sites);change(bad);let err;try{verifyX86AppTextureLayersBlitOrderControlArchive(r,prior,bad,priorSites)}catch(e){err=e}
  if(!err?.message.startsWith("X86 APP TEXTURE LAYERS BLIT ORDER CONTROL: "))throw Error("site mapping mutation accepted");rejected++;
 }
 return rejected;
}

const x86AppTextureLayersBlitOrderControlRecord=JSON.parse(readFileSync(new URL("./evidence/47670074374.json",import.meta.url),"utf8"));
const x86AppTextureLayersBlitOrderControlSites=JSON.parse(readFileSync(new URL("./evidence/batch83-diagnostic-sites.json",import.meta.url),"utf8"));
const x86AppTextureLayersBlitOrderControlArchive=verifyX86AppTextureLayersBlitOrderControlArchive(x86AppTextureLayersBlitOrderControlRecord,x86AppTextureLayersBlitSourceControlRecord,x86AppTextureLayersBlitOrderControlSites,x86AppTextureLayersBlitSourceControlSites);
const x86AppTextureLayersBlitOrderControlNegatives=checkX86AppTextureLayersBlitOrderControlArchiveNegatives(x86AppTextureLayersBlitOrderControlRecord,x86AppTextureLayersBlitSourceControlRecord,x86AppTextureLayersBlitOrderControlSites,x86AppTextureLayersBlitSourceControlSites);
// Batch 84: framebuffer-to-texture copies change the destination, but layer1 returns layer0.
function verifyX86AppTextureLayersCopySourceControlArchive(r,prior,sites,priorSites,orderPrior){
 const assert=(ok,msg)=>{if(!ok)throw Error("X86 APP TEXTURE LAYERS COPY SOURCE CONTROL: "+msg)};
 const equal=(x,y,p)=>{
  if(x===null||y===null||typeof x!=="object"||typeof y!=="object"){assert(x===y,p);return}
  assert(Array.isArray(x)===Array.isArray(y),p);
  const xk=Object.keys(x).sort(),yk=Object.keys(y).sort();assert(JSON.stringify(xk)===JSON.stringify(yk),p+" keys");
  for(const k of yk)equal(x[k],y[k],p+"."+k);
 };
 const rename=s=>s.replaceAll("BLIT_SPLIT_BINDING_CHECKS","COPY_BINDING_CHECKS").replaceAll("blitSplitBindingChecks","copyBindingChecks").replaceAll("distinctBlitReadDrawTargetGuardsRequired","distinctCopyReadFramebufferAndDestinationTextureGuardsRequired").replaceAll("blit","copy").replaceAll("Blit","Copy").replaceAll("BLIT","COPY").replaceAll("F_COPYS","F_COPIES").replaceAll('"copys"','"copies"');
 const transform=x=>JSON.parse(rename(JSON.stringify(x)));
 const run=47672129440,sourceRevision="339d3ed2af8d3a8d02fb2e0eefbc39bc2b2627ab";
 assert(prior.run===47668150908&&prior.aggregate.packageIdentity.elfMachine===62&&prior.aggregate.installedX8664AbiSelected===true&&prior.aggregate.batch82BothExact===false&&prior.aggregate.batch82Blit2DExact===true&&prior.aggregate.batch82BlitArrayExact===false&&prior.aggregate.batch82PreclearsExact===true&&orderPrior.run===47670074374&&orderPrior.aggregate.batch83BothExact===false&&orderPrior.aggregate.batch83Blit2DExact===true&&orderPrior.aggregate.batch83BlitArrayExact===false,"prior narrow positives and failures preserved");
 for(const name of ["layer0","layer1"])assert(prior.aggregate.application.native[name].blitArrayChangedBytes===0&&orderPrior.aggregate.application.native[name].blitArrayChangedBytes===0,"prior measured unchanged destination");
 const expectedSites=transform(priorSites),epochs=[[0,2,0,0,3,0,0,0],[1,3,1,1,2,1,1,1]];
 delete expectedSites.copyFilter;
 Object.assign(expectedSites,{description:"Batch84 native x86_64 framebuffer-to-texture copy from 2D versus array layer; measured crossed preclears",readbackEpochs:["sample2D_initial","preclear2D","copy2D","directArray","preclearArray","copyArray","source2D_retained","sample_final"],copyMethod:"glCopyTexSubImage2D",destinationOffset:[0,0],drawFramebufferDuringCopy:0});
 const checks={44:"s.v[F_COPY_TARGET_TEXTURES_CREATED]==1&&s.v[F_COPY_TARGET_CHECKS]==7&&s.v[F_COPY_BINDING_CHECKS]==4&&s.v[F_COPY_TARGET_CLEARS]==2&&s.v[F_COPIES]==2&&s.v[F_COPY_READBACKS]==2&&s.v[F_COPY_PRECLEAR_READBACKS]==2&&s.v[F_COPY_2D_CALLS]==1&&s.v[F_COPY_ARRAY_CALLS]==1&&s.v[F_SOURCE_2D_READBACKS]==1&&s.v[F_COPY_SOURCE_TARGET_CHECKS]==2",57:"(GLuint)get_int(GL_READ_FRAMEBUFFER_BINDING)==sourceFbo&&get_int(GL_DRAW_FRAMEBUFFER_BINDING)==0&&sourceFbo!=copyFbo&&source!=dest&&glIsFramebuffer(sourceFbo)&&glIsFramebuffer(copyFbo)",59:"get_int(GL_ACTIVE_TEXTURE)==GL_TEXTURE0&&(GLuint)get_int(GL_TEXTURE_BINDING_2D)==dest&&glIsTexture(dest)&&tex_value(GL_TEXTURE_2D,GL_TEXTURE_IMMUTABLE_FORMAT)==GL_TRUE&&tex_value(GL_TEXTURE_2D,GL_TEXTURE_IMMUTABLE_LEVELS)==1&&tex_value(GL_TEXTURE_2D,GL_TEXTURE_BASE_LEVEL)==0",60:"get_int(GL_TEXTURE_BINDING_2D_ARRAY)==0&&get_int(GL_SAMPLER_BINDING)==0&&glIsEnabled(GL_SCISSOR_TEST)==GL_FALSE&&glIsEnabled(GL_DITHER)==GL_FALSE&&glIsEnabled(GL_BLEND)==GL_FALSE"};
 for(const [id,expression] of Object.entries(checks))expectedSites.checks[+id-1]={id:+id,expression};
 equal(sites,expectedSites,"source map");
 const expected=transform(prior),a=expected.aggregate;
 Object.assign(expected,{run,job:146153451476,sourceRevision});
 for(const k of Object.keys(a).filter(k=>k.startsWith("batch82"))){a[k.replace("batch82","batch84")]=a[k];delete a[k];}
 Object.assign(a,{run:String(run),sourceRevision,evidenceKind:"owned_single_x86_64_app_native_x86_64_texture_layers_copy_source_control",batch82ExactAcceptanceRemainsFalse:true,batch83ExactAcceptanceRemainsFalse:true,batch84Layer0Exact:true,outcome:"native_x86_64_texture_layer_copy_source_control_completed_pixel_mismatch"});
 a.batch84PerArmStageExact.layer0.copyArrayExact=true;
 Object.assign(a.packageIdentity,{librarySha256:"bd0e551697c3ca45582fa4d898df8fe319dfa0e970e648179e395d0a71aba8b0",apkSha256:"877e4a2b040ca38913d10b109d1e4241a06e384fb43373f62cb50127006a982c"});
 const pixels=e=>Array.from({length:256},(_,i)=>{const x=Math.floor(i/4)%8,y=Math.floor(i/32),k=i%4;return (e===0?(x<4?[255,0,0,255]:[0,255,0,255]):e===1?(y<4?[0,0,255,255]:[255,255,255,255]):e===2?[255,0,255,255]:[0,255,255,255])[k]});
 const hash=b=>b.reduce((h,x)=>Math.imul(h^x,16777619)>>>0,2166136261),same=(x,y)=>x.filter((v,i)=>v===y[i]).length,palettes=[0,1,2,3].map(pixels);
 equal(palettes.map(hash),[518825605,3605143557,3640637381,3389604805],"independent palette hashes");
 const actualEpochs=[[0,2,0,0,3,0,0,0],[1,3,1,0,2,0,1,1]];
 const pairKeys=["source2DToCopyMatches","preclear2DToCopyMatches","sampleToDirectArrayMatches","sampleToArrayCopyMatches","preclearArrayToCopyMatches","directArrayToCopyMatches","source2DBeforeAfterMatches","sampleBeforeAfterMatches"],pairIndices=[[0,2],[1,2],[0,3],[0,5],[4,5],[3,5],[0,6],[0,7]];
 const rows={},hashes={},matches={},pairs={},changed={};
 for(let arm=0;arm<2;arm++){
  const name="layer"+arm,n=a.application.native[name],old=prior.aggregate.application.native[name],obs=actualEpochs[arm].map(p=>palettes[p]);
  n.copySourceTargetChecks=2;
  rows[name]=obs.map(b=>palettes.map(p=>same(b,p)));hashes[name]=obs.map(hash);matches[name]=epochs[arm].map((p,i)=>rows[name][i][p]);pairs[name]=pairIndices.map(([x,y])=>same(obs[x],obs[y]));
  equal(matches[name],arm===0?[256,256,256,256,256,256,256,256]:[256,256,256,128,256,128,256,256],"intended counts "+name);
  equal(pairs[name],arm===0?[256,128,256,256,128,256,256,256]:[256,192,128,128,128,256,256,256],"observed pair counts "+name);
  for(let i=0;i<8;i++){
   n["read"+i+"Matches"]=matches[name][i];n["read"+i+"Hash"]=hashes[name][i];n["read"+i+"SentinelBytes"]=0;
   for(let p=0;p<4;p++){n["read"+i+"Palette"+p+"Matches"]=rows[name][i][p];if(i!==5)assert(rows[name][i][p]===old["read"+i+"Palette"+p+"Matches"],"non-transfer observation matches prior");}
   if(i!==5)assert(hashes[name][i]===old["read"+i+"Hash"]&&matches[name][i]===old["read"+i+"Matches"],"non-array-transfer hash/count matches prior");
   n[pairKeys[i]]=pairs[name][i];
  }
  n.copy2DChangedBytes=256-pairs[name][1];n.copyArrayChangedBytes=256-pairs[name][4];changed[name]={copy2D:n.copy2DChangedBytes,copyArray:n.copyArrayChangedBytes};
  assert(n.copy2DChangedBytes===(arm===0?128:64)&&n.copyArrayChangedBytes===128&&n.directArrayToCopyMatches===256&&n.read5Palette0Matches===256,"measured change and exact direct-to-copy agreement "+name);
  assert(Object.keys(n).length===125&&n.totalByteComparisons===2048,"native schema and accounting");
 }
 Object.assign(expected.oracleSelfTest,{negativeControlsRejected:712,copySourceTargetChecksRequired:true});
 equal(r,expected,"record");
 return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:62,installedX8664AbiSelected:true,checkpointCount:71,eventsPerArm:33,readbacksPerArm:8,totalByteComparisons:4096,expectedPaletteMatchesByArm:matches,paletteMatchMatrixByArm:rows,epochHashesByArm:hashes,pairMatchesByArm:pairs,changedBytesByArm:changed,source2DExact:true,directArrayExact:false,preclearsExact:true,copy2DExact:true,copyArrayExact:false,postCopySamplingExact:true,measuredArrayCopyChanges128BytesInBothArms:true,arrayCopyMatchesDirectReadExactlyInBothArms:true,arrayCopyLayer1ReturnsLayer0Exactly:true,allOperationGuardsCompleted:true,retirementVerified:true,diagnosticCompleted:true,batch84Layer0Exact:true,batch84Layer1Exact:false,batch84BothExact:false,batch75AcceptanceRemainsFalse:true,batch76ExactAcceptanceRemainsFalse:true,batch77ExactAcceptanceRemainsFalse:true,batch78ExactAcceptanceRemainsFalse:true,batch79ExactAcceptanceRemainsFalse:true,batch80ExactAcceptanceRemainsFalse:true,batch81ExactAcceptanceRemainsFalse:true,batch82ExactAcceptanceRemainsFalse:true,batch83ExactAcceptanceRemainsFalse:true,fboTargetWriteRepairVerified:false,translationCausationEstablished:false,rootCauseEstablished:false,nativeArm64RuntimeVerified:false,physicalGpuVerified:false,gameTextureLayerPathTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkX86AppTextureLayersCopySourceControlArchiveNegatives(r,prior,sites,priorSites,orderPrior){
 let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x)),at=(x,path)=>path.reduce((v,k)=>v[k],x);
 const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyX86AppTextureLayersCopySourceControlArchive(copy,prior,sites,priorSites,orderPrior)}catch(e){err=e}if(!err?.message.startsWith("X86 APP TEXTURE LAYERS COPY SOURCE CONTROL: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
 const walk=(v,path)=>{
  if(v===null||typeof v!=="object")return;
  if(Array.isArray(v)){trial(path,a=>a.push(null));for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}}
  else{trial(path,a=>a.unexpectedRawField=1);for(const k of Object.keys(v))trial(path,a=>delete a[k]);}
  for(const [k,x] of Object.entries(v)){if(x!==null&&typeof x==="object")walk(x,[...path,k]);else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});}
 };walk(r,[]);
 trial(["aggregate"],a=>{a.batch84BothExact=true;a.batch84Layer1Exact=true;a.batch84ExactTextureLayersVerified=true;a.batch84DirectArrayExact=true;a.batch84CopyArrayExact=true;});
 trial(["aggregate"],a=>{a.batch84Layer0Exact=false;a.batch84Copy2DExact=false;});
 trial(["aggregate"],a=>{a.batch82ExactAcceptanceRemainsFalse=false;a.batch83ExactAcceptanceRemainsFalse=false;});
 trial(["aggregate"],a=>{a.rootCauseEstablished=true;a.translationCausationEstablished=true;});
 trial(["aggregate","batch84PerArmStageExact","layer1"],a=>a.copyArrayExact=true);
 trial(["aggregate","application","native"],a=>{[a.layer0,a.layer1]=[a.layer1,a.layer0]});
 trial(["aggregate","application","native","layer1"],a=>{a.copyArrayChangedBytes=0;a.preclearArrayToCopyMatches=256;});
 trial(["aggregate","application","native","layer0"],a=>{a.copySourceTargetChecks=0;a.copyBindingChecks=0;});
 trial(["aggregate","application","native","layer1"],a=>{a.directArrayToCopyMatches=128;a.read5Matches=256;a.read5Hash=3605143557;});
 trial(["aggregate","application","native","layer1"],a=>a.rawPixels=[255,0,0,255]);
 for(const change of [s=>s.arms.reverse(),s=>s.armPhaseSpan=33,s=>s.readbackEpochs.reverse(),s=>s.checks[58].expression="true",s=>s.checks.pop(),s=>s.copyMethod="glBlitFramebuffer",s=>s.drawFramebufferDuringCopy=1,s=>s.destinationOffset=[1,0]]){
  const bad=clone(sites);change(bad);let err;try{verifyX86AppTextureLayersCopySourceControlArchive(r,prior,bad,priorSites,orderPrior)}catch(e){err=e}
  if(!err?.message.startsWith("X86 APP TEXTURE LAYERS COPY SOURCE CONTROL: "))throw Error("site mapping mutation accepted");rejected++;
 }
 return rejected;
}

const x86AppTextureLayersCopySourceControlRecord=JSON.parse(readFileSync(new URL("./evidence/47672129440.json",import.meta.url),"utf8"));
const x86AppTextureLayersCopySourceControlSites=JSON.parse(readFileSync(new URL("./evidence/batch84-diagnostic-sites.json",import.meta.url),"utf8"));
const x86AppTextureLayersCopySourceControlArchive=verifyX86AppTextureLayersCopySourceControlArchive(x86AppTextureLayersCopySourceControlRecord,x86AppTextureLayersBlitSourceControlRecord,x86AppTextureLayersCopySourceControlSites,x86AppTextureLayersBlitSourceControlSites,x86AppTextureLayersBlitOrderControlRecord);
const x86AppTextureLayersCopySourceControlNegatives=checkX86AppTextureLayersCopySourceControlArchiveNegatives(x86AppTextureLayersCopySourceControlRecord,x86AppTextureLayersBlitSourceControlRecord,x86AppTextureLayersCopySourceControlSites,x86AppTextureLayersBlitSourceControlSites,x86AppTextureLayersBlitOrderControlRecord);

function verifyArmAppTextureLayersCopySourceControlArchive(r,prior,sites,priorSites){
 const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP TEXTURE LAYERS COPY SOURCE CONTROL: "+msg)};
 const clone=x=>JSON.parse(JSON.stringify(x)),canonical=x=>x===null||typeof x!=="object"?x:Array.isArray(x)?x.map(canonical):Object.fromEntries(Object.keys(x).sort().map(k=>[k,canonical(x[k])]));
 const equal=(a,b,msg)=>assert(JSON.stringify(canonical(a))===JSON.stringify(canonical(b)),msg);
 const run=47675267222,sourceRevision="feae1fa270fad4b0f720e25e6b1a48458bcd6646";
 assert(prior.run===47672129440&&prior.aggregate.packageIdentity.elfMachine===62&&prior.aggregate.batch84Layer0Exact===true&&prior.aggregate.batch84Layer1Exact===false&&prior.aggregate.batch84Copy2DExact===true&&prior.aggregate.batch84CopyArrayExact===false,"verified Batch84 baseline");
 const expected=clone(prior),a=expected.aggregate;
 Object.assign(expected,{run,job:146163487033,sourceRevision});
 for(const k of Object.keys(a).filter(k=>k.startsWith("batch84"))){a[k.replace("batch84","batch85")]=a[k];delete a[k];}
 Object.assign(a,{run:String(run),sourceRevision,evidenceKind:"owned_single_x86_64_app_translated_arm64_texture_layers_copy_source_control",batch84ExactAcceptanceRemainsFalse:true,translatedArm64CopySourceControlCompleted:true,arm64InstallAttempted:true,installedArm64AbiSelected:true,outcome:"translated_arm64_texture_layer_copy_source_control_completed_pixel_mismatch"});
 for(const k of ["nativeX8664ControlCompleted","x86_64InstallAttempted","installedX8664AbiSelected"])delete a[k];
 Object.assign(a.packageIdentity,{elfMachine:183,librarySha256:"a3ca8808e42f115ca235cccbf8e027cc7efc9a0aa6407227b9052bbf08119ed0",apkSha256:"4be42b25ffda1eb59a4b5314d9cbe69a7c3f0e38bd1334f0cd8972eb8fa6e35d"});
 for(const name of ["layer0","layer1"])a.application.native[name].machine=183;
 delete expected.oracleSelfTest.nativeX8664ElfAndPackageAdmissionRequired;expected.oracleSelfTest.translatedArm64ElfAndPackageAdmissionRequired=true;
 equal(r,expected,"full aggregate, strict architecture delta and prior archive equality");
 const map=clone(priorSites);map.description="Batch85 translated ARM64 framebuffer-to-texture copy from 2D versus array layer; measured crossed preclears";equal(sites,map,"exact diagnostic sites except architecture description");
 const palettes=Array.from({length:4},(_,p)=>Array.from({length:64},(_,i)=>p===0?(i%8<4?[255,0,0,255]:[0,255,0,255]):p===1?(i<32?[0,0,255,255]:[255,255,255,255]):p===2?[255,0,255,255]:[0,255,255,255]).flat());
 const same=(x,y)=>x.reduce((n,b,i)=>n+(b===y[i]?1:0),0),hash=x=>x.reduce((h,b)=>Math.imul(h^b,16777619)>>>0,2166136261);
 const intended=[[0,2,0,0,3,0,0,0],[1,3,1,1,2,1,1,1]],observed=[[0,2,0,0,3,0,0,0],[1,3,1,0,2,0,1,1]];
 const pairKeys=["source2DToCopyMatches","preclear2DToCopyMatches","sampleToDirectArrayMatches","sampleToArrayCopyMatches","preclearArrayToCopyMatches","directArrayToCopyMatches","source2DBeforeAfterMatches","sampleBeforeAfterMatches"],pairIndices=[[0,2],[1,2],[0,3],[0,5],[4,5],[3,5],[0,6],[0,7]];
 const matches={},rows={},hashes={},pairs={},changed={};
 for(let arm=0;arm<2;arm++){
  const name="layer"+arm,v=r.aggregate.application.native[name],actual=observed[arm].map(p=>palettes[p]);
  matches[name]=actual.map((p,i)=>same(p,palettes[intended[arm][i]]));rows[name]=actual.map(p=>palettes.map(q=>same(p,q)));hashes[name]=actual.map(hash);pairs[name]=pairIndices.map(([x,y])=>same(actual[x],actual[y]));changed[name]=[256-pairs[name][1],256-pairs[name][4]];
  equal(Array.from({length:8},(_,i)=>v["read"+i+"Matches"]),matches[name],name+" intended matches");
  equal(Array.from({length:8},(_,i)=>palettes.map((_,p)=>v["read"+i+"Palette"+p+"Matches"])),rows[name],name+" observed palette matrix");
  equal(Array.from({length:8},(_,i)=>v["read"+i+"Hash"]),hashes[name],name+" hashes");
  equal(pairKeys.map(k=>v[k]),pairs[name],name+" measured pairs");
  equal([v.copy2DChangedBytes,v.copyArrayChangedBytes],changed[name],name+" measured changes");
  assert(v.machine===183&&v.totalByteComparisons===2048&&v.eventCount===33&&v.copyBindingChecks===4&&v.copySourceTargetChecks===2&&v.glObjectsDeleted===11&&Array.from({length:8},(_,i)=>v["read"+i+"SentinelBytes"]).every(x=>x===0),name+" strict guards");
 }
 return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,translatedArm64CopySourceControlCompleted:true,checkpointCount:71,eventsPerArm:33,readbacksPerArm:8,totalByteComparisons:4096,expectedPaletteMatchesByArm:matches,paletteMatchMatrixByArm:rows,epochHashesByArm:hashes,pairMatchesByArm:pairs,changedBytesByArm:changed,source2DExact:true,directArrayExact:false,preclearsExact:true,copy2DExact:true,copyArrayExact:false,postCopySamplingExact:true,narrowArrayShader2DCopyVerified:true,arrayCopyLayer1ReturnsLayer0Exactly:true,allObservedNativeCountersMatchBatch84ExceptMachine:true,allOperationGuardsCompleted:true,retirementVerified:true,diagnosticCompleted:true,batch85Layer0Exact:true,batch85Layer1Exact:false,batch85BothExact:false,batch75AcceptanceRemainsFalse:true,batch76ExactAcceptanceRemainsFalse:true,batch77ExactAcceptanceRemainsFalse:true,batch78ExactAcceptanceRemainsFalse:true,batch79ExactAcceptanceRemainsFalse:true,batch80ExactAcceptanceRemainsFalse:true,batch81ExactAcceptanceRemainsFalse:true,batch82ExactAcceptanceRemainsFalse:true,batch83ExactAcceptanceRemainsFalse:true,batch84ExactAcceptanceRemainsFalse:true,translationCausationEstablished:false,rootCauseEstablished:false,nativeArm64RuntimeVerified:false,physicalGpuVerified:false,gameTextureLayerPathTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppTextureLayersCopySourceControlArchiveNegatives(r,prior,sites,priorSites){
 let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x)),at=(x,path)=>path.reduce((v,k)=>v[k],x);
 const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyArmAppTextureLayersCopySourceControlArchive(copy,prior,sites,priorSites)}catch(e){err=e}if(!err?.message.startsWith("ARM APP TEXTURE LAYERS COPY SOURCE CONTROL: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
 const walk=(v,path)=>{
  if(v===null||typeof v!=="object")return;
  if(Array.isArray(v)){trial(path,a=>a.push(null));for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}}
  else{trial(path,a=>a.unexpectedRawField=1);for(const k of Object.keys(v))trial(path,a=>delete a[k]);}
  for(const [k,x] of Object.entries(v)){if(x!==null&&typeof x==="object")walk(x,[...path,k]);else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});}
 };walk(r,[]);
 trial(["aggregate"],a=>{a.batch85BothExact=true;a.batch85Layer1Exact=true;a.batch85ExactTextureLayersVerified=true;a.batch85DirectArrayExact=true;a.batch85CopyArrayExact=true;});
 trial(["aggregate"],a=>{a.batch85Copy2DExact=false;a.batch85PostCopySamplingExact=false;});
 trial(["aggregate"],a=>{a.batch84ExactAcceptanceRemainsFalse=false;a.translationCausationEstablished=true;});
 trial(["aggregate"],a=>{a.nativeArm64Verified=true;a.nativeArmGuestBootVerified=true;});
 trial(["aggregate","packageIdentity"],a=>a.elfMachine=62);
 trial(["aggregate","guestIdentity"],a=>{a.abi="arm64-v8a";a.kernel="aarch64";});
 trial(["aggregate","application","native"],a=>{[a.layer0,a.layer1]=[a.layer1,a.layer0]});
 trial(["aggregate","application","native","layer1"],a=>{a.copyArrayChangedBytes=0;a.preclearArrayToCopyMatches=256;});
 trial(["aggregate","application","native","layer1"],a=>{a.directArrayToCopyMatches=128;a.read5Matches=256;a.read5Hash=3605143557;});
 trial(["aggregate","application","native","layer1"],a=>a.rawPixels=[255,0,0,255]);
 for(const change of [s=>s.arms.reverse(),s=>s.armPhaseSpan=33,s=>s.readbackEpochs.reverse(),s=>s.checks[58].expression="true",s=>s.checks.pop(),s=>s.copyMethod="glBlitFramebuffer",s=>s.drawFramebufferDuringCopy=1,s=>s.destinationOffset=[1,0]]){
  const bad=clone(sites);change(bad);let err;try{verifyArmAppTextureLayersCopySourceControlArchive(r,prior,bad,priorSites)}catch(e){err=e}
  if(!err?.message.startsWith("ARM APP TEXTURE LAYERS COPY SOURCE CONTROL: "))throw Error("site mapping mutation accepted");rejected++;
 }return rejected;
}

const armAppTextureLayersCopySourceControlRecord=JSON.parse(readFileSync(new URL("./evidence/47675267222.json",import.meta.url),"utf8"));
const armAppTextureLayersCopySourceControlSites=JSON.parse(readFileSync(new URL("./evidence/batch85-diagnostic-sites.json",import.meta.url),"utf8"));
const armAppTextureLayersCopySourceControlArchive=verifyArmAppTextureLayersCopySourceControlArchive(armAppTextureLayersCopySourceControlRecord,x86AppTextureLayersCopySourceControlRecord,armAppTextureLayersCopySourceControlSites,x86AppTextureLayersCopySourceControlSites);
const armAppTextureLayersCopySourceControlNegatives=checkArmAppTextureLayersCopySourceControlArchiveNegatives(armAppTextureLayersCopySourceControlRecord,x86AppTextureLayersCopySourceControlRecord,armAppTextureLayersCopySourceControlSites,x86AppTextureLayersCopySourceControlSites);

function verifyArmAppTextureLayersCopyOrderControlArchive(r,prior,sites,priorSites){
 const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP TEXTURE LAYERS COPY ORDER CONTROL: "+msg)};
 const clone=x=>JSON.parse(JSON.stringify(x)),canonical=x=>x===null||typeof x!=="object"?x:Array.isArray(x)?x.map(canonical):Object.fromEntries(Object.keys(x).sort().map(k=>[k,canonical(x[k])]));
 const equal=(a,b,msg)=>assert(JSON.stringify(canonical(a))===JSON.stringify(canonical(b)),msg);
 const run=47677265250,sourceRevision="bcb1bd3e9f1ae368500f4001609a476e309b2858";
 assert(prior.run===47675267222&&prior.aggregate.packageIdentity.elfMachine===183&&prior.aggregate.installedArm64AbiSelected===true&&prior.aggregate.batch85Layer0Exact===true&&prior.aggregate.batch85Layer1Exact===false&&prior.aggregate.batch85Copy2DExact===true&&prior.aggregate.batch85CopyArrayExact===false,"verified Batch85 baseline");
 const expected=clone(prior),a=expected.aggregate;
 Object.assign(expected,{run,job:146169853569,sourceRevision});
 for(const k of Object.keys(a).filter(k=>k.startsWith("batch85"))){a[k.replace("batch85","batch86")]=a[k];delete a[k];}
 Object.assign(a,{run:String(run),sourceRevision,evidenceKind:"owned_single_x86_64_app_translated_arm64_texture_layers_copy_order_control",batch85ExactAcceptanceRemainsFalse:true,translatedArm64CopyOrderControlCompleted:true,batch86InitialSamplingExact:true,batch86PostArraySamplingExact:true,outcome:"translated_arm64_texture_layer_copy_order_control_completed_pixel_mismatch"});
 delete a.translatedArm64CopySourceControlCompleted;delete a.batch86PostCopySamplingExact;
 Object.assign(a.packageIdentity,{librarySha256:"239ff12928882cc4a1a82d2a41f3ce747cd27db687a22df9df790a1a7e5ba613",apkSha256:"a5442d82d249c60f7567ca4d8ca3f137887020dafe9a1116472b81174644af1c"});
 const reorder=[0,3,4,5,7,1,2,6],intended=[[0,0,3,0,0,2,0,0],[1,1,2,1,1,3,1,1]],observed=[[0,0,3,0,0,2,0,0],[1,0,2,0,1,3,1,1]];
 const pairKeys=["source2DToCopyMatches","preclear2DToCopyMatches","sampleToDirectArrayMatches","sampleToArrayCopyMatches","preclearArrayToCopyMatches","directArrayToCopyMatches","source2DBeforeAfterMatches","sampleBeforeAfterMatches"],pairIndices=[[4,6],[5,6],[0,1],[0,3],[2,3],[1,3],[4,7],[0,4]];
 for(const name of ["layer0","layer1"]){
  const v=a.application.native[name],old=prior.aggregate.application.native[name];
  for(let i=0;i<8;i++){for(const suffix of ["Matches","Hash",...Array.from({length:4},(_,p)=>"Palette"+p+"Matches"),"SentinelBytes"])v["read"+i+suffix]=old["read"+reorder[i]+suffix];}
  delete v.noLayerFboBefore2DControlVerified;v.arrayCopyBeforePostShaderVerified=1;v.postArrayShaderBefore2DCopyVerified=1;
  const stages=a.batch86PerArmStageExact[name];delete stages.postCopySamplingExact;stages.initialSamplingExact=true;stages.postArraySamplingExact=true;
 }
 delete expected.oracleSelfTest.source2DDirectArrayCopyAndFinalSamplingSeparated;
 Object.assign(expected.oracleSelfTest,{negativeControlsRejected:718,source2DDirectArrayCopyAndPostArraySamplingSeparated:true,arrayCopyBeforePostShaderAndShaderBefore2DCopyRequired:true});
 equal(r,expected,"full aggregate, reordered independent observations and strict prior scope");
 const map=clone(priorSites);map.description="Batch86 translated ARM64 direct array copy first, fresh shader-to-2D copy second; measured crossed preclears";
 map.checks[62].expression="s.v[F_LAYER_ATTACHMENTS]==1&&s.v[F_LAYER_READBACKS]==1&&s.v[F_COPY_ARRAY_CALLS]==1&&s.v[F_COPY_2D_CALLS]==0&&s.v[F_COPIES]==1&&s.v[F_COPY_READBACKS]==1&&s.v[F_SAMPLER_DRAWS]==1&&s.v[F_SAMPLER_READBACKS]==1&&glIsFramebuffer(layerFbo)&&!glIsFramebuffer(fb[1-arm])";
 map.checks.push({id:64,expression:"s.v[F_ARRAY_COPY_BEFORE_POST_SHADER_VERIFIED]==1&&s.v[F_LAYER_ATTACHMENTS]==1&&s.v[F_COPY_ARRAY_CALLS]==1&&s.v[F_COPY_2D_CALLS]==0&&s.v[F_COPIES]==1&&s.v[F_SAMPLER_DRAWS]==2&&s.v[F_SAMPLER_READBACKS]==2&&s.v[F_COPY_PRECLEAR_READBACKS]==2&&s.v[F_SOURCE_2D_READBACKS]==0&&glIsFramebuffer(layerFbo)"});
 map.readbackEpochs=["sample2D_initial","directArray","preclearArray","copyArray","sample2D_afterArrayCopy","preclear2D","copy2D","source2D_retained_after2DCopy"];map.expectedPaletteEpochsByArm=intended;map.pairIndices=pairIndices;
 equal(sites,map,"diagnostic site and order mapping");
 const palettes=Array.from({length:4},(_,p)=>Array.from({length:64},(_,i)=>p===0?(i%8<4?[255,0,0,255]:[0,255,0,255]):p===1?(i<32?[0,0,255,255]:[255,255,255,255]):p===2?[255,0,255,255]:[0,255,255,255]).flat());
 const same=(x,y)=>x.reduce((n,b,i)=>n+(b===y[i]?1:0),0),hash=x=>x.reduce((h,b)=>Math.imul(h^b,16777619)>>>0,2166136261);
 const matches={},rows={},hashes={},pairs={},changed={};
 for(let arm=0;arm<2;arm++){
  const name="layer"+arm,v=r.aggregate.application.native[name],actual=observed[arm].map(p=>palettes[p]);
  matches[name]=actual.map((p,i)=>same(p,palettes[intended[arm][i]]));rows[name]=actual.map(p=>palettes.map(q=>same(p,q)));hashes[name]=actual.map(hash);pairs[name]=pairIndices.map(([x,y])=>same(actual[x],actual[y]));changed[name]=[256-pairs[name][1],256-pairs[name][4]];
  equal(Array.from({length:8},(_,i)=>v["read"+i+"Matches"]),matches[name],name+" intended matches");
  equal(Array.from({length:8},(_,i)=>palettes.map((_,p)=>v["read"+i+"Palette"+p+"Matches"])),rows[name],name+" observed palette matrix");
  equal(Array.from({length:8},(_,i)=>v["read"+i+"Hash"]),hashes[name],name+" hashes");
  equal(pairKeys.map(k=>v[k]),pairs[name],name+" measured pairs");
  equal([v.copy2DChangedBytes,v.copyArrayChangedBytes],changed[name],name+" measured changes");
  assert(v.machine===183&&v.totalByteComparisons===2048&&v.eventCount===33&&v.copyBindingChecks===4&&v.copySourceTargetChecks===2&&v.glObjectsDeleted===11&&v.arrayCopyBeforePostShaderVerified===1&&v.postArrayShaderBefore2DCopyVerified===1&&v.samplerDraws===2&&Array.from({length:8},(_,i)=>v["read"+i+"SentinelBytes"]).every(x=>x===0),name+" strict guards");
 }
 return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,translatedArm64CopyOrderControlCompleted:true,checkpointCount:71,eventsPerArm:33,readbacksPerArm:8,totalByteComparisons:4096,expectedPaletteMatchesByArm:matches,paletteMatchMatrixByArm:rows,epochHashesByArm:hashes,pairMatchesByArm:pairs,changedBytesByArm:changed,source2DExact:true,directArrayExact:false,preclearsExact:true,copy2DExact:true,copyArrayExact:false,initialSamplingExact:true,postArraySamplingExact:true,narrowFreshShader2DCopyAfterArrayCopyVerified:true,arrayCopyLayer1ReturnsLayer0Exactly:true,allOperationGuardsCompleted:true,retirementVerified:true,diagnosticCompleted:true,batch86Layer0Exact:true,batch86Layer1Exact:false,batch86BothExact:false,batch75AcceptanceRemainsFalse:true,batch76ExactAcceptanceRemainsFalse:true,batch77ExactAcceptanceRemainsFalse:true,batch78ExactAcceptanceRemainsFalse:true,batch79ExactAcceptanceRemainsFalse:true,batch80ExactAcceptanceRemainsFalse:true,batch81ExactAcceptanceRemainsFalse:true,batch82ExactAcceptanceRemainsFalse:true,batch83ExactAcceptanceRemainsFalse:true,batch84ExactAcceptanceRemainsFalse:true,batch85ExactAcceptanceRemainsFalse:true,translationCausationEstablished:false,rootCauseEstablished:false,nativeArm64RuntimeVerified:false,physicalGpuVerified:false,gameTextureLayerPathTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppTextureLayersCopyOrderControlArchiveNegatives(r,prior,sites,priorSites){
 let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x)),at=(x,path)=>path.reduce((v,k)=>v[k],x);
 const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyArmAppTextureLayersCopyOrderControlArchive(copy,prior,sites,priorSites)}catch(e){err=e}if(!err?.message.startsWith("ARM APP TEXTURE LAYERS COPY ORDER CONTROL: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
 const walk=(v,path)=>{
  if(v===null||typeof v!=="object")return;
  if(Array.isArray(v)){trial(path,a=>a.push(null));for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}}
  else{trial(path,a=>a.unexpectedRawField=1);for(const k of Object.keys(v))trial(path,a=>delete a[k]);}
  for(const [k,x] of Object.entries(v)){if(x!==null&&typeof x==="object")walk(x,[...path,k]);else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});}
 };walk(r,[]);
 trial(["aggregate"],a=>{a.batch86BothExact=true;a.batch86Layer1Exact=true;a.batch86ExactTextureLayersVerified=true;a.batch86DirectArrayExact=true;a.batch86CopyArrayExact=true;});
 trial(["aggregate"],a=>{a.batch86Copy2DExact=false;a.batch86PostArraySamplingExact=false;});
 trial(["aggregate"],a=>{a.batch85ExactAcceptanceRemainsFalse=false;a.translationCausationEstablished=true;});
 trial(["aggregate"],a=>{a.nativeArm64Verified=true;a.nativeArmGuestBootVerified=true;});
 trial(["aggregate","application","native"],a=>{[a.layer0,a.layer1]=[a.layer1,a.layer0]});
 trial(["aggregate","application","native","layer1"],a=>{a.copyArrayChangedBytes=0;a.preclearArrayToCopyMatches=256;});
 trial(["aggregate","application","native","layer1"],a=>{a.arrayCopyBeforePostShaderVerified=0;a.postArrayShaderBefore2DCopyVerified=0;});
 trial(["aggregate","application","native","layer1"],a=>{a.samplerDraws=1;a.samplerReadbacks=1;});
 trial(["aggregate","application","native","layer1"],a=>{a.read4Matches=128;a.read4Hash=518825605;a.read6Matches=128;});
 trial(["aggregate","application","native","layer1"],a=>a.rawPixels=[255,0,0,255]);
 for(const change of [s=>s.arms.reverse(),s=>s.armPhaseSpan=33,s=>s.readbackEpochs.reverse(),s=>s.checks[62].expression="true",s=>s.checks[63].expression="true",s=>s.checks.pop(),s=>s.copyMethod="glBlitFramebuffer",s=>s.drawFramebufferDuringCopy=1,s=>s.destinationOffset=[1,0],s=>s.pairIndices[0]=[0,6]]){
  const bad=clone(sites);change(bad);let err;try{verifyArmAppTextureLayersCopyOrderControlArchive(r,prior,bad,priorSites)}catch(e){err=e}
  if(!err?.message.startsWith("ARM APP TEXTURE LAYERS COPY ORDER CONTROL: "))throw Error("site mapping mutation accepted");rejected++;
 }return rejected;
}

const armAppTextureLayersCopyOrderControlRecord=JSON.parse(readFileSync(new URL("./evidence/47677265250.json",import.meta.url),"utf8"));
const armAppTextureLayersCopyOrderControlSites=JSON.parse(readFileSync(new URL("./evidence/batch86-diagnostic-sites.json",import.meta.url),"utf8"));
const armAppTextureLayersCopyOrderControlArchive=verifyArmAppTextureLayersCopyOrderControlArchive(armAppTextureLayersCopyOrderControlRecord,armAppTextureLayersCopySourceControlRecord,armAppTextureLayersCopyOrderControlSites,armAppTextureLayersCopySourceControlSites);
const armAppTextureLayersCopyOrderControlNegatives=checkArmAppTextureLayersCopyOrderControlArchiveNegatives(armAppTextureLayersCopyOrderControlRecord,armAppTextureLayersCopySourceControlRecord,armAppTextureLayersCopyOrderControlSites,armAppTextureLayersCopySourceControlSites);

function verifyArmAppTextureLayersCopyAlternatingControlArchive(r,prior,sites,priorSites){
 const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP TEXTURE LAYERS COPY ALTERNATING CONTROL: "+msg)};
 const clone=x=>JSON.parse(JSON.stringify(x)),canonical=x=>x===null||typeof x!=="object"?x:Array.isArray(x)?x.map(canonical):Object.fromEntries(Object.keys(x).sort().map(k=>[k,canonical(x[k])]));
 const equal=(a,b,msg)=>assert(JSON.stringify(canonical(a))===JSON.stringify(canonical(b)),msg);
 const run=47679330829,sourceRevision="86aa0f804ac34a0a709a6d5b254c7e6ec47866ba";
 assert(prior.run===47677265250&&prior.aggregate.packageIdentity.elfMachine===183&&prior.aggregate.installedArm64AbiSelected===true&&prior.aggregate.batch86Copy2DExact===true&&prior.aggregate.batch86PostArraySamplingExact===true&&prior.aggregate.batch86CopyArrayExact===false&&prior.aggregate.batch86BothExact===false,"verified Batch86 baseline");
 const expected=clone(prior),a=expected.aggregate;
 Object.assign(expected,{run,job:146176460580,sourceRevision});
 for(const k of Object.keys(a).filter(k=>k.startsWith("batch86")))delete a[k];
 delete a.translatedArm64CopyOrderControlCompleted;
 Object.assign(a,{run:String(run),sourceRevision,evidenceKind:"owned_single_x86_64_app_translated_arm64_texture_layers_copy_alternating_control",nativeLayerAttachmentSwitchingVerified:false,batch86ExactAcceptanceRemainsFalse:true,translatedArm64AlternatingCopyControlCompleted:true,batch87StageExact:{shaderSamplesExact:true,preclearsExact:true,copiesExact:true,retainedSourcesExact:true,priorCopiesRetainedExact:true,alternatingRouteExact:true},batch87AlternatingRouteExact:true,batch87SingleContextVerified:true,batch87DirectArrayPathTested:false,batch87ExactTextureLayersVerified:false,outcome:"translated_arm64_texture_layer_alternating_copy_completed_exact_route"});
 a.publicSdkInventory.availableGiBAtStart=83;
 Object.assign(a.packageIdentity,{librarySha256:"36b6d04f17ffdf53f4b15458d4a54bf1407f23f0d227a8e8f6daabdd8bf6b2a7",apkSha256:"fc1e3ffd26aaf3dfc18ba8cbc0ab284b19e6db87adebf3537f943e1c5b9f6d84"});
 Object.assign(a.instrumentationStatus,{checkpointCount:41,lastCheckpoint:40,lastNativePhase:37});
 const v=clone(prior.aggregate.application.native.layer0);
 for(const k of Object.keys(v))if(/^read\d/.test(k)||["arm","source2DToCopyMatches","preclear2DToCopyMatches","sampleToDirectArrayMatches","sampleToArrayCopyMatches","preclearArrayToCopyMatches","directArrayToCopyMatches","source2DBeforeAfterMatches","sampleBeforeAfterMatches","copy2DChangedBytes","copyArrayChangedBytes","noLayerFboBeforeInitialSamplingVerified","arrayCopyBeforePostShaderVerified","postArrayShaderBefore2DCopyVerified"].includes(k))delete v[k];
 Object.assign(v,{layerAttachments:0,layerTargetChecks:0,targetAttachmentChecks:10,samplerBindingsVerified:3,samplerDraws:3,samplerTargetClears:3,layerReadbacks:0,samplerReadbacks:3,totalByteComparisons:3584,copyTargetChecks:12,copyBindingChecks:6,copyTargetClears:3,copies:3,copyReadbacks:3,copyPreclearReadbacks:3,source2DReadbacks:3,copy2DCalls:3,copyArrayCalls:0,copySourceTargetChecks:3,noArrayFboThroughoutVerified:1,sameContextCycleChecks:3,priorCopyReadbacks:2,eventCount:37});
 const epochs=[0,2,0,0,0,1,3,1,1,1,0,2,0,0],readbackEpochs=["sample0","preclear0","copy0","source0Retained","copy0BeforeOverwrite","sample1","preclear1","copy1","source1Retained","copy1BeforeOverwrite","sample0Again","preclear0Again","copy0Again","source0AgainRetained"];
 const pairKeys=["cycle0SourceToCopyMatches","cycle0PreclearToCopyMatches","cycle0SourceRetainedMatches","cycle1SourceToCopyMatches","cycle1PreclearToCopyMatches","cycle1SourceRetainedMatches","cycle2SourceToCopyMatches","cycle2PreclearToCopyMatches","cycle2SourceRetainedMatches","firstCopyRetainedBeforeOverwriteMatches","secondCopyRetainedBeforeOverwriteMatches","firstToSecondCopyMatches","secondToThirdCopyMatches","firstToThirdCopyMatches"],pairIndices=[[0,2],[1,2],[0,3],[5,7],[6,7],[5,8],[10,12],[11,12],[10,13],[2,4],[7,9],[2,7],[7,12],[2,12]];
 const palettes=Array.from({length:4},(_,p)=>Array.from({length:64},(_,i)=>p===0?(i%8<4?[255,0,0,255]:[0,255,0,255]):p===1?(i<32?[0,0,255,255]:[255,255,255,255]):p===2?[255,0,255,255]:[0,255,255,255]).flat());
 const same=(x,y)=>x.reduce((n,b,i)=>n+(b===y[i]?1:0),0),hash=x=>x.reduce((h,b)=>Math.imul(h^b,16777619)>>>0,2166136261),images=epochs.map(p=>palettes[p]);
 const matches=images.map(()=>256),rows=images.map(p=>palettes.map(q=>same(p,q))),hashes=images.map(hash),pairs=pairIndices.map(([x,y])=>same(images[x],images[y])),changed=[256-pairs[1],256-pairs[4],256-pairs[7]];
 for(let i=0;i<14;i++){v["read"+i+"Matches"]=matches[i];v["read"+i+"Hash"]=hashes[i];v["read"+i+"SentinelBytes"]=0;for(let p=0;p<4;p++)v["read"+i+"Palette"+p+"Matches"]=rows[i][p];v[pairKeys[i]]=pairs[i];}
 for(let i=0;i<3;i++)v["cycle"+i+"ChangedBytes"]=changed[i];
 a.application.native=v;a.application.trace=Array.from({length:37},(_,i)=>i+1);a.application.lastCompletedPhase=37;
 expected.oracleSelfTest={oracleSelfTestPassed:true,negativeControlsRejected:463,oneContextThreeAlternatingCyclesRequired:true,freshPreclearsAndPriorCopyRetentionRequired:true,independentPaletteMatrixVerified:true,pixelMismatchCompletionAcceptedWithoutExactPass:true,strictOperationGuardsRequired:true,priorAcceptanceNotPromoted:true,translatedArm64ElfAndPackageAdmissionRequired:true,comparableGuestConfigurationRequired:true,enumNamespaceCollisionRejected:true,boundedCheckpointClassifierVerified:true,failedAssertionDiagnosticVerified:true};
 equal(r,expected,"full aggregate, independently generated alternating palettes and counters");
 const oldIds=[1,2,3,4,5,6,7,8,10,11,12,13,14,15,57,58,59,60,61,62,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,37,38,39,40,41,42,36,0,0,0,43,44,45,46,47,48,49,50,51,52,53,54,55];
 const checks=oldIds.map((id,i)=>({id:i+1,expression:id?priorSites.checks[id-1].expression:""}));
 checks[10].expression="readIndex>=0&&readIndex<14&&epoch>=0&&epoch<4";
 checks[19].expression="layer==-1";
 for(let i=0;i<3;i++)checks[47+i].expression=`eglGetCurrentContext()==ctx&&eglGetCurrentDisplay()==d&&eglGetCurrentSurface(EGL_DRAW)==surface&&eglGetCurrentSurface(EGL_READ)==surface&&s.v[F_COPIES]==${i}&&s.v[F_SAMPLER_DRAWS]==${i}&&s.v[F_PRIOR_COPY_READBACKS]==${i}&&s.v[F_LAYER_ATTACHMENTS]==0&&!glIsFramebuffer(fb[0])&&!glIsFramebuffer(fb[1])`;
 checks[50].expression="s.v[F_LAYER_ATTACHMENTS]==0&&s.v[F_LAYER_TARGET_CHECKS]==0&&s.v[F_LAYER_READBACKS]==0&&s.v[F_COPY_ARRAY_CALLS]==0&&!glIsFramebuffer(fb[0])&&!glIsFramebuffer(fb[1])";
 checks[51].expression="s.v[F_SAME_CONTEXT_CYCLE_CHECKS]==3&&s.v[F_COPY_TARGET_TEXTURES_CREATED]==1&&s.v[F_COPY_TARGET_CHECKS]==12&&s.v[F_COPY_BINDING_CHECKS]==6&&s.v[F_COPY_TARGET_CLEARS]==3&&s.v[F_COPIES]==3&&s.v[F_COPY_READBACKS]==3&&s.v[F_COPY_PRECLEAR_READBACKS]==3&&s.v[F_COPY_2D_CALLS]==3&&s.v[F_SOURCE_2D_READBACKS]==3&&s.v[F_COPY_SOURCE_TARGET_CHECKS]==3&&s.v[F_PRIOR_COPY_READBACKS]==2&&s.v[F_SAMPLER_DRAWS]==3&&s.v[F_SAMPLER_READBACKS]==3&&s.v[F_TARGET_ATTACHMENT_CHECKS]==10";
 checks[53].expression="s.v[F_TOTAL_BYTE_COMPARISONS]==3584";
 const map={schema:1,description:"Batch87 single translated ARM64 context alternating 0,1,0 through shared 2D destinations; prior copies read before overwrite",checks,nativeCheckpointOffset:3,expectedTraceLength:37,side:8,layers:2,readbackEpochs,expectedPaletteEpochs:epochs,pairIndices,layerSequence:[0,1,0],copyRect:[0,0,8,8],copyMethod:"glCopyTexSubImage2D",destinationOffset:[0,0],drawFramebufferDuringCopy:0};
 equal(sites,map,"independent diagnostic site and read-order mapping");
 assert(Object.keys(v).length===174&&r.aggregate.application.native.contextCreated===1&&r.aggregate.application.native.contextDestroyed===1,"single context and exact schema");
 return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,checkpointCount:41,events:37,readbacks:14,totalByteComparisons:3584,layerSequence:[0,1,0],expectedPaletteMatches:matches,paletteMatchMatrix:rows,epochHashes:hashes,pairMatches:pairs,changedBytes:changed,singleContextVerified:true,sameContextCycleChecks:3,shaderSamplesExact:true,preclearsExact:true,copiesExact:true,retainedSourcesExact:true,priorCopiesRetainedExact:true,firstThirdCopyExact:true,alternatingRouteExact:true,directArrayPathTested:false,batch87ExactTextureLayersVerified:false,allOperationGuardsCompleted:true,retirementVerified:true,diagnosticCompleted:true,batch75AcceptanceRemainsFalse:true,batch76ExactAcceptanceRemainsFalse:true,batch77ExactAcceptanceRemainsFalse:true,batch78ExactAcceptanceRemainsFalse:true,batch79ExactAcceptanceRemainsFalse:true,batch80ExactAcceptanceRemainsFalse:true,batch81ExactAcceptanceRemainsFalse:true,batch82ExactAcceptanceRemainsFalse:true,batch83ExactAcceptanceRemainsFalse:true,batch84ExactAcceptanceRemainsFalse:true,batch85ExactAcceptanceRemainsFalse:true,batch86ExactAcceptanceRemainsFalse:true,translationCausationEstablished:false,rootCauseEstablished:false,nativeArm64RuntimeVerified:false,physicalGpuVerified:false,gameTextureLayerPathTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppTextureLayersCopyAlternatingControlArchiveNegatives(r,prior,sites,priorSites){
 let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x)),at=(x,path)=>path.reduce((v,k)=>v[k],x);
 const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyArmAppTextureLayersCopyAlternatingControlArchive(copy,prior,sites,priorSites)}catch(e){err=e}if(!err?.message.startsWith("ARM APP TEXTURE LAYERS COPY ALTERNATING CONTROL: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
 const walk=(v,path)=>{
  if(v===null||typeof v!=="object")return;
  if(Array.isArray(v)){trial(path,a=>a.push(null));for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}}
  else{trial(path,a=>a.unexpectedRawField=1);for(const k of Object.keys(v))trial(path,a=>delete a[k]);}
  for(const [k,x] of Object.entries(v)){if(x!==null&&typeof x==="object")walk(x,[...path,k]);else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});}
 };walk(r,[]);
 trial(["aggregate"],a=>{a.batch87DirectArrayPathTested=true;a.batch87ExactTextureLayersVerified=true;a.nativeLayerAttachmentSwitchingVerified=true;});
 trial(["aggregate"],a=>{a.batch87AlternatingRouteExact=false;a.batch87StageExact.alternatingRouteExact=false;});
 trial(["aggregate"],a=>{a.batch86ExactAcceptanceRemainsFalse=false;a.translationCausationEstablished=true;});
 trial(["aggregate"],a=>{a.nativeArm64Verified=true;a.nativeArmGuestBootVerified=true;});
 trial(["aggregate","application","native"],a=>{a.contextCreated=3;a.contextDestroyed=3;a.sameContextCycleChecks=0;});
 trial(["aggregate","application","native"],a=>{a.priorCopyReadbacks=0;a.firstCopyRetainedBeforeOverwriteMatches=0;});
 trial(["aggregate","application","native"],a=>{a.layerAttachments=1;a.copyArrayCalls=1;a.noArrayFboThroughoutVerified=0;});
 trial(["aggregate","application","native"],a=>{a.read7Matches=128;a.read7Hash=518825605;a.firstToSecondCopyMatches=256;});
 trial(["aggregate","application","native"],a=>{a.cycle1ChangedBytes=0;a.cycle1PreclearToCopyMatches=256;});
 trial(["aggregate","application","native"],a=>a.rawPixels=[255,0,0,255]);
 for(const change of [s=>s.layerSequence.reverse().splice(1,1,0),s=>s.expectedTraceLength=33,s=>s.readbackEpochs.reverse(),s=>s.checks[47].expression="true",s=>s.checks[49].expression="true",s=>s.checks[50].expression="true",s=>s.checks.pop(),s=>s.copyMethod="glBlitFramebuffer",s=>s.drawFramebufferDuringCopy=1,s=>s.destinationOffset=[1,0],s=>s.pairIndices[9]=[0,4],s=>s.expectedPaletteEpochs[5]=0]){
  const bad=clone(sites);change(bad);let err;try{verifyArmAppTextureLayersCopyAlternatingControlArchive(r,prior,bad,priorSites)}catch(e){err=e}
  if(!err?.message.startsWith("ARM APP TEXTURE LAYERS COPY ALTERNATING CONTROL: "))throw Error("site mapping mutation accepted");rejected++;
 }return rejected;
}

const armAppTextureLayersCopyAlternatingControlRecord=JSON.parse(readFileSync(new URL("./evidence/47679330829.json",import.meta.url),"utf8"));
const armAppTextureLayersCopyAlternatingControlSites=JSON.parse(readFileSync(new URL("./evidence/batch87-diagnostic-sites.json",import.meta.url),"utf8"));
const armAppTextureLayersCopyAlternatingControlArchive=verifyArmAppTextureLayersCopyAlternatingControlArchive(armAppTextureLayersCopyAlternatingControlRecord,armAppTextureLayersCopyOrderControlRecord,armAppTextureLayersCopyAlternatingControlSites,armAppTextureLayersCopyOrderControlSites);
const armAppTextureLayersCopyAlternatingControlNegatives=checkArmAppTextureLayersCopyAlternatingControlArchiveNegatives(armAppTextureLayersCopyAlternatingControlRecord,armAppTextureLayersCopyOrderControlRecord,armAppTextureLayersCopyAlternatingControlSites,armAppTextureLayersCopyOrderControlSites);

function verifyArmAppTextureLayersCopyInterleavedControlArchive(r,prior,sites,priorSites){
 const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP TEXTURE LAYERS COPY INTERLEAVED CONTROL: "+msg)};
 const clone=x=>JSON.parse(JSON.stringify(x)),canonical=x=>x===null||typeof x!=="object"?x:Array.isArray(x)?x.map(canonical):Object.fromEntries(Object.keys(x).sort().map(k=>[k,canonical(x[k])]));
 const equal=(a,b,msg)=>assert(JSON.stringify(canonical(a))===JSON.stringify(canonical(b)),msg);
 const run=47681312289,sourceRevision="bfd2a3879c0c9f9b569bd9dea30a6ea7e4662eb0";
 assert(prior.run===47679330829&&prior.aggregate.packageIdentity.elfMachine===183&&prior.aggregate.installedArm64AbiSelected===true&&prior.aggregate.batch87AlternatingRouteExact===true&&prior.aggregate.batch87SingleContextVerified===true&&prior.aggregate.batch87DirectArrayPathTested===false&&prior.aggregate.batch87ExactTextureLayersVerified===false,"verified Batch87 baseline");
 const expected=clone(prior),a=expected.aggregate;
 Object.assign(expected,{run,job:146182764144,sourceRevision});
 for(const k of Object.keys(a).filter(k=>k.startsWith("batch87")))delete a[k];
 delete a.translatedArm64AlternatingCopyControlCompleted;
 Object.assign(a,{run:String(run),sourceRevision,evidenceKind:"owned_single_x86_64_app_translated_arm64_texture_layers_copy_interleaved_control",nativeLayerAttachmentSwitchingVerified:true,batch87ExactAcceptanceRemainsFalse:true,translatedArm64InterleavedCopyControlCompleted:true,batch88StageExact:{shaderSamplesExact:true,preclearsExact:true,copiesExact:true,retainedSourcesExact:true,priorCopiesRetainedExact:true,directReadsExact:false,alternatingRouteExact:true,combinedReadCopyExact:false},batch88AlternatingRouteExact:true,batch88SingleContextVerified:true,batch88DirectReadsExact:false,batch88CombinedReadCopyExact:false,batch88DirectArrayPathTested:true,batch88ExactTextureLayersVerified:false,outcome:"translated_arm64_texture_layer_interleaved_copy_completed_direct_or_route_mismatch"});
 Object.assign(a.packageIdentity,{librarySha256:"dea7a329fcef17adfeb2dcc9ffdde6cb41adace8a2a8aaca037edea8949795d6",apkSha256:"23682fb3685f909d54e6e0fab95e4f99532a43ed62245a761eee0a4cc8e300ef"});
 Object.assign(a.instrumentationStatus,{checkpointCount:44,lastCheckpoint:43,lastNativePhase:40});
 const v=clone(prior.aggregate.application.native);for(const k of Object.keys(v))if(/^read\d/.test(k)||k==="noArrayFboThroughoutVerified")delete v[k];
 Object.assign(v,{layerAttachments:3,layerTargetChecks:6,layerReadbacks:3,totalByteComparisons:4352,reusedLayerFboReadSequenceVerified:1,directReadBeforeShaderChecks:3,eventCount:40});
 const epochs=[0,0,2,0,0,0,1,1,3,1,1,1,0,0,2,0,0],observed=[0,0,2,0,0,0,0,1,3,1,1,1,0,0,2,0,0],direct=[0,6,12],shader=[1,7,13],remap=Array.from({length:14},(_,i)=>i+1+(i>=5?1:0)+(i>=10?1:0));
 const readbackEpochs=["directArray0","sample0","preclear0","copy0","source0Retained","copy0BeforeOverwrite","directArray1","sample1","preclear1","copy1","source1Retained","copy1BeforeOverwrite","directArray0Again","sample0Again","preclear0Again","copy0Again","source0AgainRetained"];
 const pairKeys=["cycle0SourceToCopyMatches","cycle0PreclearToCopyMatches","cycle0SourceRetainedMatches","cycle1SourceToCopyMatches","cycle1PreclearToCopyMatches","cycle1SourceRetainedMatches","cycle2SourceToCopyMatches","cycle2PreclearToCopyMatches","cycle2SourceRetainedMatches","firstCopyRetainedBeforeOverwriteMatches","secondCopyRetainedBeforeOverwriteMatches","firstToSecondCopyMatches","secondToThirdCopyMatches","firstToThirdCopyMatches","cycle0DirectToShaderMatches","cycle1DirectToShaderMatches","cycle2DirectToShaderMatches"],pairIndices=[...priorSites.pairIndices.map(([x,y])=>[remap[x],remap[y]]),...direct.map((x,i)=>[x,shader[i]])];
 const palettes=Array.from({length:4},(_,p)=>Array.from({length:64},(_,i)=>p===0?(i%8<4?[255,0,0,255]:[0,255,0,255]):p===1?(i<32?[0,0,255,255]:[255,255,255,255]):p===2?[255,0,255,255]:[0,255,255,255]).flat());
 const same=(x,y)=>x.reduce((n,b,i)=>n+(b===y[i]?1:0),0),hash=x=>x.reduce((h,b)=>Math.imul(h^b,16777619)>>>0,2166136261),images=observed.map(p=>palettes[p]);
 const matches=images.map((p,i)=>same(p,palettes[epochs[i]])),rows=images.map(p=>palettes.map(q=>same(p,q))),hashes=images.map(hash),pairs=pairIndices.map(([x,y])=>same(images[x],images[y])),changed=[256-pairs[1],256-pairs[4],256-pairs[7]];
 for(let i=0;i<17;i++){v["read"+i+"Matches"]=matches[i];v["read"+i+"Hash"]=hashes[i];v["read"+i+"SentinelBytes"]=0;for(let p=0;p<4;p++)v["read"+i+"Palette"+p+"Matches"]=rows[i][p];v[pairKeys[i]]=pairs[i];}
 for(let i=0;i<3;i++)v["cycle"+i+"ChangedBytes"]=changed[i];
 a.application.native=v;a.application.trace=Array.from({length:40},(_,i)=>i+1);a.application.lastCompletedPhase=40;
 Object.assign(expected.oracleSelfTest,{negativeControlsRejected:523,reusedArrayFboReadBeforeEachShaderRequired:true,directMismatchDoesNotInvalidateExactShaderCopyRoute:true});
 equal(r,expected,"full aggregate, independently generated palettes and counters");
 for(let i=0;i<14;i++)for(const suffix of ["Matches","Hash","SentinelBytes",...Array.from({length:4},(_,p)=>"Palette"+p+"Matches")])assert(v["read"+remap[i]+suffix]===prior.aggregate.application.native["read"+i+suffix],"Batch87 narrow route retained");
 const checks=priorSites.checks.map(x=>x.expression);checks.splice(8,0,"attach_value(GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LAYER)==layer&&get_int(GL_TEXTURE_BINDING_2D_ARRAY)==0");
 checks[11]="readIndex>=0&&readIndex<17&&epoch>=0&&epoch<4";
 for(let k=0;k<3;k++){
  const layer=k===1?1:0;
  checks[48+2*k]=`eglGetCurrentContext()==ctx&&eglGetCurrentDisplay()==d&&eglGetCurrentSurface(EGL_DRAW)==surface&&eglGetCurrentSurface(EGL_READ)==surface&&s.v[F_COPIES]==${k}&&s.v[F_SAMPLER_DRAWS]==${k}&&s.v[F_PRIOR_COPY_READBACKS]==${k}&&s.v[F_LAYER_ATTACHMENTS]==${k}&&s.v[F_LAYER_READBACKS]==${k}&&s.v[F_DIRECT_READ_BEFORE_SHADER_CHECKS]==${k}&&${k===0?"!":""}glIsFramebuffer(fb[0])&&!glIsFramebuffer(fb[1])`;
  checks.splice(49+2*k,0,`eglGetCurrentContext()==ctx&&s.v[F_LAYER_ATTACHMENTS]==${k+1}&&s.v[F_LAYER_READBACKS]==${k+1}&&s.v[F_LAYER_TARGET_CHECKS]==${2*(k+1)}&&s.v[F_SAMPLER_DRAWS]==${k}&&s.v[F_COPY_2D_CALLS]==${k}&&attach_value(GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LAYER)==${layer}&&(GLuint)get_int(GL_READ_FRAMEBUFFER_BINDING)==fb[0]&&(GLuint)get_int(GL_DRAW_FRAMEBUFFER_BINDING)==fb[0]`);
 }
 checks[54]="s.v[F_LAYER_ATTACHMENTS]==3&&s.v[F_LAYER_TARGET_CHECKS]==6&&s.v[F_LAYER_READBACKS]==3&&s.v[F_DIRECT_READ_BEFORE_SHADER_CHECKS]==3&&s.v[F_COPY_ARRAY_CALLS]==0&&glIsFramebuffer(fb[0])&&!glIsFramebuffer(fb[1])";
 checks[57]="s.v[F_TOTAL_BYTE_COMPARISONS]==4352";
 const map={schema:1,description:"Batch88 one translated ARM64 context interleaved direct array reads and fresh shader copies; reused layer FBO and 2D targets",checks:checks.map((expression,i)=>({id:i+1,expression})),nativeCheckpointOffset:3,expectedTraceLength:40,side:8,layers:2,readbackEpochs,expectedPaletteEpochs:epochs,pairIndices,layerSequence:[0,1,0],directReadIndices:direct,shaderReadIndices:shader,copyRect:[0,0,8,8],copyMethod:"glCopyTexSubImage2D",destinationOffset:[0,0],drawFramebufferDuringCopy:0};
 equal(sites,map,"independent diagnostic site and read-order mapping");
 assert(Object.keys(v).length===199&&v.contextCreated===1&&v.contextDestroyed===1,"single context and exact schema");
 return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,checkpointCount:44,events:40,readbacks:17,totalByteComparisons:4352,layerSequence:[0,1,0],expectedPaletteMatches:matches,paletteMatchMatrix:rows,epochHashes:hashes,pairMatches:pairs,changedBytes:changed,directIntendedMatches:direct.map(i=>matches[i]),directToShaderMatches:pairs.slice(14),narrowRouteMatches:remap.reduce((n,i)=>n+matches[i],0),singleContextVerified:true,reusedLayerFboVerified:true,sameContextCycleChecks:3,directReadBeforeShaderChecks:3,shaderSamplesExact:true,preclearsExact:true,copiesExact:true,retainedSourcesExact:true,priorCopiesRetainedExact:true,firstThirdCopyExact:true,directReadsExact:false,alternatingRouteExact:true,combinedReadCopyExact:false,directArrayPathTested:true,layer1DirectReadReturnsLayer0Exactly:true,batch88ExactTextureLayersVerified:false,allOperationGuardsCompleted:true,retirementVerified:true,diagnosticCompleted:true,batch75AcceptanceRemainsFalse:true,batch76ExactAcceptanceRemainsFalse:true,batch77ExactAcceptanceRemainsFalse:true,batch78ExactAcceptanceRemainsFalse:true,batch79ExactAcceptanceRemainsFalse:true,batch80ExactAcceptanceRemainsFalse:true,batch81ExactAcceptanceRemainsFalse:true,batch82ExactAcceptanceRemainsFalse:true,batch83ExactAcceptanceRemainsFalse:true,batch84ExactAcceptanceRemainsFalse:true,batch85ExactAcceptanceRemainsFalse:true,batch86ExactAcceptanceRemainsFalse:true,batch87ExactAcceptanceRemainsFalse:true,translationCausationEstablished:false,rootCauseEstablished:false,nativeArm64RuntimeVerified:false,physicalGpuVerified:false,gameTextureLayerPathTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppTextureLayersCopyInterleavedControlArchiveNegatives(r,prior,sites,priorSites){
 let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x)),at=(x,path)=>path.reduce((v,k)=>v[k],x);
 const trial=(path,mutate)=>{const copy=clone(r);mutate(at(copy,path));let err;try{verifyArmAppTextureLayersCopyInterleavedControlArchive(copy,prior,sites,priorSites)}catch(e){err=e}if(!err?.message.startsWith("ARM APP TEXTURE LAYERS COPY INTERLEAVED CONTROL: "))throw Error("mutation not rejected at "+path.join("."));rejected++};
 const walk=(v,path)=>{
  if(v===null||typeof v!=="object")return;
  if(Array.isArray(v)){trial(path,a=>a.push(null));for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}}
  else{trial(path,a=>a.unexpectedRawField=1);for(const k of Object.keys(v))trial(path,a=>delete a[k]);}
  for(const [k,x] of Object.entries(v)){if(x!==null&&typeof x==="object")walk(x,[...path,k]);else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});}
 };walk(r,[]);
 trial(["aggregate"],a=>{a.batch88DirectReadsExact=true;a.batch88CombinedReadCopyExact=true;a.batch88ExactTextureLayersVerified=true;a.batch88StageExact.directReadsExact=true;a.batch88StageExact.combinedReadCopyExact=true;});
 trial(["aggregate"],a=>{a.batch88AlternatingRouteExact=false;a.batch88StageExact.alternatingRouteExact=false;});
 trial(["aggregate"],a=>{a.batch87ExactAcceptanceRemainsFalse=false;a.translationCausationEstablished=true;});
 trial(["aggregate"],a=>{a.nativeArm64Verified=true;a.nativeArmGuestBootVerified=true;});
 trial(["aggregate","application","native"],a=>{a.contextCreated=3;a.contextDestroyed=3;a.sameContextCycleChecks=0;});
 trial(["aggregate","application","native"],a=>{a.priorCopyReadbacks=0;a.firstCopyRetainedBeforeOverwriteMatches=0;});
 trial(["aggregate","application","native"],a=>{a.layerAttachments=0;a.copyArrayCalls=1;a.reusedLayerFboReadSequenceVerified=0;});
 trial(["aggregate","application","native"],a=>{a.read6Matches=256;a.read6Hash=3605143557;a.cycle1DirectToShaderMatches=256;});
 trial(["aggregate","application","native"],a=>{a.read9Matches=128;a.read9Hash=518825605;a.firstToSecondCopyMatches=256;});
 trial(["aggregate","application","native"],a=>{a.cycle1ChangedBytes=0;a.cycle1PreclearToCopyMatches=256;});
 trial(["aggregate","application","native"],a=>a.rawPixels=[255,0,0,255]);
 for(const change of [s=>s.layerSequence[1]=0,s=>s.expectedTraceLength=37,s=>s.readbackEpochs.reverse(),s=>s.checks[49].expression="true",s=>s.checks[51].expression="true",s=>s.checks[53].expression="true",s=>s.checks.pop(),s=>s.copyMethod="glBlitFramebuffer",s=>s.drawFramebufferDuringCopy=1,s=>s.destinationOffset=[1,0],s=>s.pairIndices[15]=[1,7],s=>s.expectedPaletteEpochs[6]=0,s=>s.directReadIndices[1]=7,s=>s.shaderReadIndices[1]=6]){
  const bad=clone(sites);change(bad);let err;try{verifyArmAppTextureLayersCopyInterleavedControlArchive(r,prior,bad,priorSites)}catch(e){err=e}
  if(!err?.message.startsWith("ARM APP TEXTURE LAYERS COPY INTERLEAVED CONTROL: "))throw Error("site mapping mutation accepted");rejected++;
 }return rejected;
}

const armAppTextureLayersCopyInterleavedControlRecord=JSON.parse(readFileSync(new URL("./evidence/47681312289.json",import.meta.url),"utf8"));
const armAppTextureLayersCopyInterleavedControlSites=JSON.parse(readFileSync(new URL("./evidence/batch88-diagnostic-sites.json",import.meta.url),"utf8"));
const armAppTextureLayersCopyInterleavedControlArchive=verifyArmAppTextureLayersCopyInterleavedControlArchive(armAppTextureLayersCopyInterleavedControlRecord,armAppTextureLayersCopyAlternatingControlRecord,armAppTextureLayersCopyInterleavedControlSites,armAppTextureLayersCopyAlternatingControlSites);
const armAppTextureLayersCopyInterleavedControlNegatives=checkArmAppTextureLayersCopyInterleavedControlArchiveNegatives(armAppTextureLayersCopyInterleavedControlRecord,armAppTextureLayersCopyAlternatingControlRecord,armAppTextureLayersCopyInterleavedControlSites,armAppTextureLayersCopyAlternatingControlSites);

function verifyArmAppTextureLayersDualCopyControlArchives(r,f,prior,sites,failedSites,priorSites){
 const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP TEXTURE LAYERS DUAL COPY CONTROL: "+msg)};
 const clone=x=>JSON.parse(JSON.stringify(x)),canonical=x=>x===null||typeof x!=="object"?x:Array.isArray(x)?x.map(canonical):Object.fromEntries(Object.keys(x).sort().map(k=>[k,canonical(x[k])]));
 const equal=(a,b,msg)=>assert(JSON.stringify(canonical(a))===JSON.stringify(canonical(b)),msg);
 const run=47683361865,sourceRevision="a83ead363748f17d98fe61b9ea21fbdb59ae5ada",failedRun=47683302744,failedRevision="41d6904368d9ddc0c6c61ae922de9766385ab338";
 assert(prior.run===47681312289&&prior.aggregate.packageIdentity.elfMachine===183&&prior.aggregate.installedArm64AbiSelected===true&&prior.aggregate.batch88AlternatingRouteExact===true&&prior.aggregate.batch88SingleContextVerified===true&&prior.aggregate.batch88DirectReadsExact===false&&prior.aggregate.batch88CombinedReadCopyExact===false&&prior.aggregate.batch88ExactTextureLayersVerified===false,"verified Batch88 baseline");
 const expected=clone(prior),a=expected.aggregate;
 Object.assign(expected,{run,job:146189282614,sourceRevision});
 for(const k of Object.keys(a).filter(k=>k.startsWith("batch88")))delete a[k];
 delete a.translatedArm64InterleavedCopyControlCompleted;
 Object.assign(a,{run:String(run),sourceRevision,evidenceKind:"owned_single_x86_64_app_translated_arm64_texture_layers_dual_copy_control",batch88ExactAcceptanceRemainsFalse:true,translatedArm64DualCopyControlCompleted:true,batch89StageExact:{shaderSamplesExact:true,preclearsExact:true,copiesExact:true,retainedSourcesExact:true,priorCopiesRetainedExact:true,directReadsExact:false,arrayPreclearsExact:true,arrayCopiesExact:false,arrayCopiesMatchDirectReads:true,alternatingRouteExact:true,combinedReadCopyExact:false},batch89AlternatingRouteExact:true,batch89SingleContextVerified:true,batch89DirectReadsExact:false,batch89ArrayCopiesExact:false,batch89ArrayCopiesMatchDirectReads:true,batch89CombinedReadCopyExact:false,batch89DirectArrayPathTested:true,batch89ExactTextureLayersVerified:false,outcome:"translated_arm64_texture_layer_dual_copy_completed_direct_or_route_mismatch"});
 a.publicSdkInventory.availableGiBAtStart=87;
 Object.assign(a.packageIdentity,{librarySha256:"c271a662b53d65d3d03f4f76490149e9560e1f381e50dce409f4d9f206c49319",apkSha256:"7b80a16de53558f57be9d0136382c1bccb3ec253d896daf7ffc44e645f7d7f12"});
 Object.assign(a.instrumentationStatus,{checkpointCount:50,lastCheckpoint:49,lastNativePhase:46});
 const v=clone(prior.aggregate.application.native);for(const k of Object.keys(v))if(/^read\d/.test(k))delete v[k];
 Object.assign(v,{totalByteComparisons:5888,copyTargetChecks:21,copyBindingChecks:12,copyTargetClears:6,copies:6,copyReadbacks:6,copyPreclearReadbacks:6,copyArrayCalls:3,copySourceTargetChecks:6,arrayCopyBeforeShaderChecks:3,eventCount:46});
 const epochs=[0,3,0,0,2,0,0,0,1,2,1,1,3,1,1,1,0,3,0,0,2,0,0],observed=[0,3,0,0,2,0,0,0,0,2,0,1,3,1,1,1,0,3,0,0,2,0,0],remap=Array.from({length:17},(_,i)=>i+(i>=1?2:0)+(i>=7?2:0)+(i>=13?2:0)),direct=[0,8,16],shader=[3,11,19],arrayPre=[1,9,17],arrayCopy=[2,10,18];
 const readbackEpochs=["directArray0","preclearArray0","copyArray0","sample0","preclear0","copy0","source0Retained","copy0BeforeOverwrite","directArray1","preclearArray1","copyArray1","sample1","preclear1","copy1","source1Retained","copy1BeforeOverwrite","directArray0Again","preclearArray0Again","copyArray0Again","sample0Again","preclear0Again","copy0Again","source0AgainRetained"];
 const pairKeys=["cycle0SourceToCopyMatches","cycle0PreclearToCopyMatches","cycle0SourceRetainedMatches","cycle1SourceToCopyMatches","cycle1PreclearToCopyMatches","cycle1SourceRetainedMatches","cycle2SourceToCopyMatches","cycle2PreclearToCopyMatches","cycle2SourceRetainedMatches","firstCopyRetainedBeforeOverwriteMatches","secondCopyRetainedBeforeOverwriteMatches","firstToSecondCopyMatches","secondToThirdCopyMatches","firstToThirdCopyMatches","cycle0DirectToShaderMatches","cycle1DirectToShaderMatches","cycle2DirectToShaderMatches",...[0,1,2].flatMap(k=>["cycle"+k+"DirectToArrayCopyMatches","cycle"+k+"ArrayPreclearToCopyMatches","cycle"+k+"ArrayCopyToShaderMatches"])],pairIndices=[...priorSites.pairIndices.map(([x,y])=>[remap[x],remap[y]]),...[0,1,2].flatMap(k=>[[direct[k],arrayCopy[k]],[arrayPre[k],arrayCopy[k]],[arrayCopy[k],shader[k]]])];
 const palettes=Array.from({length:4},(_,p)=>Array.from({length:64},(_,i)=>p===0?(i%8<4?[255,0,0,255]:[0,255,0,255]):p===1?(i<32?[0,0,255,255]:[255,255,255,255]):p===2?[255,0,255,255]:[0,255,255,255]).flat());
 const same=(x,y)=>x.reduce((n,b,i)=>n+(b===y[i]?1:0),0),hash=x=>x.reduce((h,b)=>Math.imul(h^b,16777619)>>>0,2166136261),images=observed.map(p=>palettes[p]);
 const matches=images.map((p,i)=>same(p,palettes[epochs[i]])),rows=images.map(p=>palettes.map(q=>same(p,q))),hashes=images.map(hash),pairs=pairIndices.map(([x,y])=>same(images[x],images[y])),changed=[256-pairs[1],256-pairs[4],256-pairs[7]],arrayChanged=[256-pairs[18],256-pairs[21],256-pairs[24]];
 for(let i=0;i<23;i++){v["read"+i+"Matches"]=matches[i];v["read"+i+"Hash"]=hashes[i];v["read"+i+"SentinelBytes"]=0;for(let p=0;p<4;p++)v["read"+i+"Palette"+p+"Matches"]=rows[i][p];}
 for(let i=0;i<pairKeys.length;i++)v[pairKeys[i]]=pairs[i];
 for(let i=0;i<3;i++){v["cycle"+i+"ChangedBytes"]=changed[i];v["cycle"+i+"ArrayChangedBytes"]=arrayChanged[i];}
 a.application.native=v;a.application.trace=Array.from({length:46},(_,i)=>i+1);a.application.lastCompletedPhase=46;
 Object.assign(expected.oracleSelfTest,{negativeControlsRejected:651,arrayCopyBeforeEachFreshShaderRequired:true,perCycleCopyOrderCountsVerified:true,arrayCopyMismatchOrNoOpDoesNotInvalidateExactShaderRoute:true});
 equal(r,expected,"corrected full aggregate, independent palettes and counters");
 for(let i=0;i<17;i++)for(const suffix of ["Matches","Hash","SentinelBytes",...Array.from({length:4},(_,p)=>"Palette"+p+"Matches")])assert(v["read"+remap[i]+suffix]===prior.aggregate.application.native["read"+i+suffix],"Batch88 readback outcomes retained");
 const checks=priorSites.checks.map(x=>x.expression);
 checks[11]="readIndex>=0&&readIndex<23&&epoch>=0&&epoch<4";checks[20]="layer==-1||layer==0||layer==1";
 for(let k=0;k<3;k++){
  const oldGuard=`s.v[F_COPIES]==${k}&&s.v[F_SAMPLER_DRAWS]==${k}&&s.v[F_PRIOR_COPY_READBACKS]==${k}`,guard=`s.v[F_COPIES]==${2*k}&&s.v[F_COPY_ARRAY_CALLS]==${k}&&s.v[F_COPY_2D_CALLS]==${k}&&s.v[F_ARRAY_COPY_BEFORE_SHADER_CHECKS]==${k}&&s.v[F_SAMPLER_DRAWS]==${k}&&s.v[F_PRIOR_COPY_READBACKS]==${k}`;
  assert(checks[48+3*k].includes(oldGuard),"prior cycle guard");
  checks[48+3*k]=checks[48+3*k].replace(oldGuard,guard);
  checks.splice(50+3*k,0,`eglGetCurrentContext()==ctx&&s.v[F_DIRECT_READ_BEFORE_SHADER_CHECKS]==${k+1}&&s.v[F_COPY_ARRAY_CALLS]==${k+1}&&s.v[F_COPY_2D_CALLS]==${k}&&s.v[F_COPIES]==${2*k+1}&&s.v[F_COPY_PRECLEAR_READBACKS]==${2*k+1}&&s.v[F_COPY_READBACKS]==${2*k+1}&&s.v[F_SAMPLER_DRAWS]==${k}&&(GLuint)get_int(GL_READ_FRAMEBUFFER_BINDING)==fb[3]&&(GLuint)get_int(GL_DRAW_FRAMEBUFFER_BINDING)==fb[3]`);
 }
 checks[57]=checks[57].replace("s.v[F_DIRECT_READ_BEFORE_SHADER_CHECKS]==3&&s.v[F_COPY_ARRAY_CALLS]==0","s.v[F_DIRECT_READ_BEFORE_SHADER_CHECKS]==3&&s.v[F_ARRAY_COPY_BEFORE_SHADER_CHECKS]==3&&s.v[F_COPY_ARRAY_CALLS]==3");
 for(const [key,n,m] of [["COPY_TARGET_CHECKS",12,21],["COPY_BINDING_CHECKS",6,12],["COPY_TARGET_CLEARS",3,6],["COPIES",3,6],["COPY_READBACKS",3,6],["COPY_PRECLEAR_READBACKS",3,6],["COPY_SOURCE_TARGET_CHECKS",3,6]])checks[58]=checks[58].replace(`s.v[F_${key}]==${n}&&`,`s.v[F_${key}]==${m}&&`);
 checks[60]="s.v[F_TOTAL_BYTE_COMPARISONS]==5888";
 const map={schema:1,description:"Batch89 same translated ARM64 context, reused layer FBO and 2D targets; measured direct array-source copy before each fresh shader-source copy",checks:checks.map((expression,i)=>({id:i+1,expression})),nativeCheckpointOffset:3,expectedTraceLength:46,side:8,layers:2,readbackEpochs,expectedPaletteEpochs:epochs,pairIndices,layerSequence:[0,1,0],directReadIndices:direct,shaderReadIndices:shader,arrayPreclearIndices:arrayPre,arrayCopyIndices:arrayCopy,copyRect:[0,0,8,8],copyMethod:"glCopyTexSubImage2D",destinationOffset:[0,0],drawFramebufferDuringCopy:0};
 equal(sites,map,"corrected independent diagnostic site map");
 const originalMap=clone(map);originalMap.checks[53].expression=originalMap.checks[53].expression.replace("s.v[F_COPIES]==3&&s.v[F_COPY_PRECLEAR_READBACKS]==3&&s.v[F_COPY_READBACKS]==3","s.v[F_COPIES]==6&&s.v[F_COPY_PRECLEAR_READBACKS]==6&&s.v[F_COPY_READBACKS]==6");
 equal(failedSites,originalMap,"superseded site54 map");
 const incomplete=clone(expected),b=incomplete.aggregate;
 Object.assign(incomplete,{run:failedRun,job:146189085620,sourceRevision:failedRevision});Object.assign(b,{run:String(failedRun),sourceRevision:failedRevision});
 b.publicSdkInventory.availableGiBAtStart=83;
 Object.assign(b.packageIdentity,{librarySha256:"7c14b791cfc790e1491d17f10a04a9cd6252b3f530533558ec52d3d7ef9f4058",apkSha256:"c7ff405bc61b15490d7ab48a10e63bac07f91b52ef349731ca314a1ab49c9b6e"});
 for(const k of ["nativeEs3PbufferContextVerified","nativeArrayLayerStorageVerified","nativeLayerAttachmentSwitchingVerified","nativeArraySamplerPixelsVerified","nativeTextureLayerRetirementVerified","probeCompleted","diagnosticCompleted","allOperationGuardsCompleted","translatedArm64DualCopyControlCompleted","batch89AlternatingRouteExact","batch89SingleContextVerified","batch89DirectReadsExact","batch89ArrayCopiesExact","batch89ArrayCopiesMatchDirectReads","batch89CombinedReadCopyExact","batch89DirectArrayPathTested","batch89ExactTextureLayersVerified"])b[k]=false;
 b.batch89StageExact={};Object.assign(b.instrumentationStatus,{completionCodeCategory:"canceled",checkpointCount:31,lastCheckpoint:30,lastNativePhase:27});b.instrumentationResultCode=0;b.failureStage="native_texture_layers_instrumentation";b.outcome="native_texture_layers_diagnostic_incomplete";
 Object.assign(b.application,{outcome:"incomplete",trace:[],native:{},lastCompletedPhase:27,nativeDiagnostic:{lastCompletedPhase:27,failedCheck:54}});
 incomplete.oracleSelfTest.negativeControlsRejected=650;delete incomplete.oracleSelfTest.perCycleCopyOrderCountsVerified;
 equal(f,incomplete,"superseded incomplete observation and preserved guard failure");
 assert(Object.keys(v).length===254&&v.contextCreated===1&&v.contextDestroyed===1,"single context and exact schema");
 const narrow=Array.from({length:23},(_,i)=>i).filter(i=>!direct.includes(i)&&!arrayPre.includes(i)&&!arrayCopy.includes(i));
 return {archivedRecordsChecked:2,run,failedRun,failedNativePhase:27,failedCheck:54,failedCheckpointCount:31,failedCountersWithheld:true,supersededGuardCounts:[6,6,6],correctedGuardCounts:[3,3,3],guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,checkpointCount:50,events:46,readbacks:23,totalByteComparisons:5888,layerSequence:[0,1,0],expectedPaletteMatches:matches,paletteMatchMatrix:rows,epochHashes:hashes,pairMatches:pairs,changedBytes:changed,arrayChangedBytes:arrayChanged,directIntendedMatches:direct.map(i=>matches[i]),arrayCopyIntendedMatches:arrayCopy.map(i=>matches[i]),arrayCopyToDirectMatches:[pairs[17],pairs[20],pairs[23]],narrowRouteMatches:narrow.reduce((n,i)=>n+matches[i],0),singleContextVerified:true,reusedLayerFboVerified:true,sameContextCycleChecks:3,directReadBeforeShaderChecks:3,arrayCopyBeforeShaderChecks:3,shaderSamplesExact:true,preclearsExact:true,copiesExact:true,retainedSourcesExact:true,priorCopiesRetainedExact:true,firstThirdCopyExact:true,directReadsExact:false,arrayPreclearsExact:true,arrayCopiesExact:false,arrayCopiesMatchDirectReads:true,alternatingRouteExact:true,combinedReadCopyExact:false,directArrayPathTested:true,layer1DirectReadAndArrayCopyReturnLayer0Exactly:true,batch89ExactTextureLayersVerified:false,allOperationGuardsCompleted:true,retirementVerified:true,diagnosticCompleted:true,batch75AcceptanceRemainsFalse:true,batch76ExactAcceptanceRemainsFalse:true,batch77ExactAcceptanceRemainsFalse:true,batch78ExactAcceptanceRemainsFalse:true,batch79ExactAcceptanceRemainsFalse:true,batch80ExactAcceptanceRemainsFalse:true,batch81ExactAcceptanceRemainsFalse:true,batch82ExactAcceptanceRemainsFalse:true,batch83ExactAcceptanceRemainsFalse:true,batch84ExactAcceptanceRemainsFalse:true,batch85ExactAcceptanceRemainsFalse:true,batch86ExactAcceptanceRemainsFalse:true,batch87ExactAcceptanceRemainsFalse:true,batch88ExactAcceptanceRemainsFalse:true,translationCausationEstablished:false,rootCauseEstablished:false,nativeArm64RuntimeVerified:false,physicalGpuVerified:false,gameTextureLayerPathTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppTextureLayersDualCopyControlArchiveNegatives(r,f,prior,sites,failedSites,priorSites){
 let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x)),at=(x,path)=>path.reduce((v,k)=>v[k],x);
 const verify=(a,b,c,d)=>verifyArmAppTextureLayersDualCopyControlArchives(a,b,prior,c,d,priorSites);
 const reject=(a,b,c,d,msg)=>{let err;try{verify(a,b,c,d)}catch(e){err=e}if(!err?.message.startsWith("ARM APP TEXTURE LAYERS DUAL COPY CONTROL: "))throw Error("mutation not rejected "+msg);rejected++};
 const trial=(which,path,mutate)=>{const a=clone(which?f:r);mutate(at(a,path));reject(which?r:a,which?a:f,sites,failedSites,path.join("."));};
 const walk=(which,v,path)=>{
  if(v===null||typeof v!=="object")return;
  if(Array.isArray(v)){trial(which,path,a=>a.push(null));for(let i=0;i<v.length;i++){trial(which,path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(which,path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}}
  else{trial(which,path,a=>a.unexpectedRawField=1);for(const k of Object.keys(v))trial(which,path,a=>delete a[k]);}
  for(const [k,x] of Object.entries(v)){if(x!==null&&typeof x==="object")walk(which,x,[...path,k]);else trial(which,path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});}
 };walk(0,r,[]);walk(1,f,[]);
 trial(0,["aggregate"],a=>{a.batch89DirectReadsExact=true;a.batch89ArrayCopiesExact=true;a.batch89CombinedReadCopyExact=true;a.batch89ExactTextureLayersVerified=true;});
 trial(0,["aggregate"],a=>{a.batch89AlternatingRouteExact=false;a.batch89StageExact.alternatingRouteExact=false;});
 trial(0,["aggregate"],a=>{a.batch88ExactAcceptanceRemainsFalse=false;a.translationCausationEstablished=true;});
 trial(0,["aggregate"],a=>{a.nativeArm64Verified=true;a.nativeArmGuestBootVerified=true;});
 trial(0,["aggregate","application","native"],a=>{a.contextCreated=3;a.contextDestroyed=3;a.sameContextCycleChecks=0;});
 trial(0,["aggregate","application","native"],a=>{a.priorCopyReadbacks=0;a.firstCopyRetainedBeforeOverwriteMatches=0;});
 trial(0,["aggregate","application","native"],a=>{a.copyArrayCalls=0;a.arrayCopyBeforeShaderChecks=0;});
 trial(0,["aggregate","application","native"],a=>{a.read10Matches=256;a.read10Hash=3605143557;a.cycle1ArrayCopyToShaderMatches=256;});
 trial(0,["aggregate","application","native"],a=>{a.read13Matches=128;a.read13Hash=518825605;a.firstToSecondCopyMatches=256;});
 trial(0,["aggregate","application","native"],a=>{a.cycle1ArrayChangedBytes=0;a.cycle1ArrayPreclearToCopyMatches=256;});
 trial(0,["aggregate","application","native"],a=>a.rawPixels=[255,0,0,255]);
 trial(1,["aggregate","application"],a=>{a.native=r.aggregate.application.native;a.trace=r.aggregate.application.trace;});
 trial(1,["aggregate","application","nativeDiagnostic"],a=>{a.failedCheck=57;a.lastCompletedPhase=46;});
 trial(1,["aggregate"],a=>{a.batch89AlternatingRouteExact=true;a.probeCompleted=true;a.diagnosticCompleted=true;});
 reject(f,r,sites,failedSites,"swapped record identities");
 reject(r,f,failedSites,sites,"swapped source maps");
 for(const change of [s=>s.layerSequence[1]=0,s=>s.expectedTraceLength=40,s=>s.readbackEpochs.reverse(),s=>s.checks[50].expression="true",s=>s.checks[53].expression="true",s=>s.checks[56].expression="true",s=>s.checks.pop(),s=>s.copyMethod="glBlitFramebuffer",s=>s.drawFramebufferDuringCopy=1,s=>s.destinationOffset=[1,0],s=>s.pairIndices[20]=[8,11],s=>s.expectedPaletteEpochs[10]=0,s=>s.directReadIndices[1]=11,s=>s.shaderReadIndices[1]=8,s=>s.arrayPreclearIndices[1]=10,s=>s.arrayCopyIndices[1]=9]){
  const bad=clone(sites);change(bad);reject(r,f,bad,failedSites,"corrected map");const badOld=clone(failedSites);change(badOld);reject(r,f,sites,badOld,"superseded map");
 }return rejected;
}

const armAppTextureLayersDualCopyControlRecord=JSON.parse(readFileSync(new URL("./evidence/47683361865.json",import.meta.url),"utf8"));
const armAppTextureLayersDualCopyControlFailedRecord=JSON.parse(readFileSync(new URL("./evidence/47683302744.json",import.meta.url),"utf8"));
const armAppTextureLayersDualCopyControlSites=JSON.parse(readFileSync(new URL("./evidence/batch89-diagnostic-sites.json",import.meta.url),"utf8"));
const armAppTextureLayersDualCopyControlFailedSites=JSON.parse(readFileSync(new URL("./evidence/batch89-superseded-diagnostic-sites.json",import.meta.url),"utf8"));
const armAppTextureLayersDualCopyControlArchive=verifyArmAppTextureLayersDualCopyControlArchives(armAppTextureLayersDualCopyControlRecord,armAppTextureLayersDualCopyControlFailedRecord,armAppTextureLayersCopyInterleavedControlRecord,armAppTextureLayersDualCopyControlSites,armAppTextureLayersDualCopyControlFailedSites,armAppTextureLayersCopyInterleavedControlSites);
const armAppTextureLayersDualCopyControlNegatives=checkArmAppTextureLayersDualCopyControlArchiveNegatives(armAppTextureLayersDualCopyControlRecord,armAppTextureLayersDualCopyControlFailedRecord,armAppTextureLayersCopyInterleavedControlRecord,armAppTextureLayersDualCopyControlSites,armAppTextureLayersDualCopyControlFailedSites,armAppTextureLayersCopyInterleavedControlSites);

function verifyArmAppTextureLayersPartialCopyControlArchive(r,prior,sites,priorSites){
 const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP TEXTURE LAYERS PARTIAL COPY CONTROL: "+msg)};
 const clone=x=>JSON.parse(JSON.stringify(x)),canonical=x=>x===null||typeof x!=="object"?x:Array.isArray(x)?x.map(canonical):Object.fromEntries(Object.keys(x).sort().map(k=>[k,canonical(x[k])]));
 const equal=(a,b,msg)=>assert(JSON.stringify(canonical(a))===JSON.stringify(canonical(b)),msg);
 const run=47686418557,sourceRevision="8020f6665e14701c92e3488393ec844a952194cc";
 assert(prior.run===47679330829&&prior.aggregate.packageIdentity.elfMachine===183&&prior.aggregate.installedArm64AbiSelected===true&&prior.aggregate.batch87AlternatingRouteExact===true&&prior.aggregate.batch87SingleContextVerified===true&&prior.aggregate.batch87DirectArrayPathTested===false&&prior.aggregate.batch87ExactTextureLayersVerified===false,"verified Batch87 structural baseline");
 const expected=clone(prior),a=expected.aggregate;
 Object.assign(expected,{run,job:146198830491,sourceRevision});
 for(const k of Object.keys(a).filter(k=>k.startsWith("batch87")))delete a[k];
 delete a.translatedArm64AlternatingCopyControlCompleted;
 Object.assign(a,{run:String(run),sourceRevision,evidenceKind:"owned_single_x86_64_app_translated_arm64_texture_layers_partial_copy_control",batch87ExactAcceptanceRemainsFalse:true,batch88ExactAcceptanceRemainsFalse:true,batch89ExactAcceptanceRemainsFalse:true,translatedArm64PartialCopyControlCompleted:true,batch90StageExact:{shaderSamplesExact:true,initialDestinationExact:true,preCopyEpochsExact:true,partialCopiesExact:true,retainedSourcesExact:true,priorCopiesRetainedExact:true,copiedRegionsMatchSource:true,copiedRegionsExact:true,untouchedBytesPreserved:true,untouchedBytesExact:true,cumulativePartialRouteExact:true},batch90CumulativePartialRouteExact:true,batch90SingleContextVerified:true,batch90UntouchedBytesPreserved:true,batch90CopiedRegionsExact:true,batch90DirectArrayPathTested:false,batch90ExactTextureLayersVerified:false,outcome:"translated_arm64_texture_layer_partial_copy_completed_exact_route"});
 Object.assign(a.packageIdentity,{librarySha256:"8d8c2fbb778307f9bd41af24e81ff9187eb55f3702fb5eb15c323d731e30446d",apkSha256:"605625b9d8825bbde5474109ac63fa4f93794e23afbaba9fd48f4eeda8e639e9"});
 const v=clone(prior.aggregate.application.native);for(const k of Object.keys(v))if(/^read\d/.test(k)||k.includes("SourceToCopyMatches")||k.includes("PreclearToCopyMatches"))delete v[k];
 Object.assign(v,{copyTargetChecks:10,copyTargetClears:1,copyPreclearReadbacks:1,copyBeforeReadbacks:2,partialRectChecks:3,nonoverlapRectSequenceVerified:1});
 const rectangles=[[2,1,1,1,3,2],[1,3,5,1,2,3],[4,4,2,5,3,2]],layerSequence=[0,1,0],epochs=[0,2,3,0,3,1,3,4,1,4,0,4,5,0],readbackEpochs=["sample0","initialDestination","partial0","source0Retained","partial0BeforeNextDraw","sample1","destinationBeforePartial1","partial1","source1Retained","partial1BeforeNextDraw","sample0Again","destinationBeforePartial2","partial2","source0AgainRetained"];
 const palettes=[0,1].map(layer=>Array.from({length:64},(_,i)=>[16+112*layer+i%8,32+112*layer+Math.floor(i/8),48+128*layer+i,255]).flat());
 palettes.push(Array.from({length:64},()=>[255,0,255,255]).flat());
 const occupied=new Set(),masks=[];
 for(let k=0;k<3;k++){
  const [sx,sy,dx,dy,w,h]=rectangles[k],dst=palettes[2+k].slice(),mask=[];
  assert(Math.min(sx,sy,dx,dy)>0&&sx+w<=8&&sy+h<=8&&dx+w<=8&&dy+h<=8&&w*h===6,"nonzero bounded region");
  for(let y=0;y<h;y++)for(let x=0;x<w;x++){
   const d=((dy+y)*8+dx+x)*4,s=((sy+y)*8+sx+x)*4;
   assert(!occupied.has(d),"disjoint destination");occupied.add(d);
   for(let ch=0;ch<4;ch++){mask.push(d+ch);dst[d+ch]=palettes[layerSequence[k]][s+ch];}
  }
  masks.push(mask);palettes.push(dst);
 }
 assert(occupied.size===18&&palettes.every(p=>p.length===256&&!p.includes(165))&&palettes.slice(0,2).every(p=>new Set(Array.from({length:64},(_,i)=>p.slice(i*4,i*4+4).join(","))).size===64),"coordinate unique and sentinel distinct");
 const same=(x,y)=>x.reduce((n,b,i)=>n+(b===y[i]?1:0),0),hash=x=>x.reduce((h,b)=>Math.imul(h^b,16777619)>>>0,2166136261),images=epochs.map(p=>palettes[p]);
 const matches=images.map((p,i)=>same(p,palettes[epochs[i]])),rows=images.map(p=>palettes.map(q=>same(p,q))),hashes=images.map(hash);
 const pairIndices=priorSites.pairIndices,pairKeys=["cycle0FullSourceToDestinationMatches","cycle0BeforeToAfterMatches","cycle0SourceRetainedMatches","cycle1FullSourceToDestinationMatches","cycle1BeforeToAfterMatches","cycle1SourceRetainedMatches","cycle2FullSourceToDestinationMatches","cycle2BeforeToAfterMatches","cycle2SourceRetainedMatches","firstCopyRetainedBeforeOverwriteMatches","secondCopyRetainedBeforeOverwriteMatches","firstToSecondCopyMatches","secondToThirdCopyMatches","firstToThirdCopyMatches"],pairs=pairIndices.map(([x,y])=>same(images[x],images[y]));
 for(let i=0;i<14;i++){v["read"+i+"Matches"]=matches[i];v["read"+i+"Hash"]=hashes[i];v["read"+i+"SentinelBytes"]=0;for(let p=0;p<6;p++)v["read"+i+"Palette"+p+"Matches"]=rows[i][p];v[pairKeys[i]]=pairs[i];}
 const regions=[];
 for(let k=0;k<3;k++){
  const [sx,sy,dx,dy,w,h]=rectangles[k],sample=images[5*k],before=images[5*k+1],after=images[5*k+2],region=[0,0,0,0,0,0],suffix=["RegionSourceMatches","RegionExpectedMatches","OutsidePriorMatches","OutsideExpectedMatches","RegionChangedBytes","OutsideChangedBytes"];
  for(let i=0;i<256;i++){
   const x=(i>>2)%8,y=Math.floor(i/32),ch=i%4;
   if(masks[k].includes(i)){const s=((sy+y-dy)*8+sx+x-dx)*4+ch;region[0]+=after[i]===sample[s];region[1]+=after[i]===palettes[k+3][i];region[4]+=after[i]!==before[i];}
   else{region[2]+=after[i]===before[i];region[3]+=after[i]===palettes[k+3][i];region[5]+=after[i]!==before[i];}
  }
  suffix.forEach((s,i)=>v["cycle"+k+s]=region[i]);v["cycle"+k+"ChangedBytes"]=256-pairs[1+3*k];regions.push(region);
  equal(region,[24,24,232,232,18,0],"independent region oracle");
  assert(region[4]+region[5]===v["cycle"+k+"ChangedBytes"],"region arithmetic");
 }
 a.application.native=v;
 delete expected.oracleSelfTest.freshPreclearsAndPriorCopyRetentionRequired;
 Object.assign(expected.oracleSelfTest,{negativeControlsRejected:569,singleInitialClearAndPriorCopyRetentionRequired:true,coordinateUniqueSourcesAndDisjointPartialRectanglesRequired:true,noOpOffsetAndOutsideWriteFixturesVerified:true,labWrapperNameShadowRejected:true});
 equal(r,expected,"full aggregate and six independently generated epochs");
 const checks=priorSites.checks.map(x=>x.expression);
 checks[10]="readIndex>=0&&readIndex<14&&epoch>=0&&epoch<6";
 checks[18]="epoch==2&&s->v[F_COPY_TARGET_CLEARS]==0&&s->v[F_COPIES]==0";
 checks[19]="layer==-1&&epoch>=3&&epoch<=5&&s->v[F_COPIES]==epoch-3";
 checks.splice(20,0,"r.sx>0&&r.sy>0&&r.dx>0&&r.dy>0&&r.w>0&&r.h>0&&r.sx+r.w<=SIDE&&r.sy+r.h<=SIDE&&r.dx+r.w<=SIDE&&r.dy+r.h<=SIDE&&r.w*r.h*4==24","r.dx+r.w<=p.dx||p.dx+p.w<=r.dx||r.dy+r.h<=p.dy||p.dy+p.h<=r.dy");
 for(let k=0;k<3;k++){
  const old=`s.v[F_COPIES]==${k}&&s.v[F_SAMPLER_DRAWS]==${k}&&s.v[F_PRIOR_COPY_READBACKS]==${k}`,fresh=`s.v[F_COPIES]==${k}&&s.v[F_PARTIAL_RECT_CHECKS]==${k}&&s.v[F_COPY_TARGET_CLEARS]==${k===0?0:1}&&s.v[F_COPY_BEFORE_READBACKS]==${Math.max(0,k-1)}&&s.v[F_SAMPLER_DRAWS]==${k}&&s.v[F_PRIOR_COPY_READBACKS]==${k}`;
  assert(checks[49+k].includes(old),"prior cycle guard");checks[49+k]=checks[49+k].replace(old,fresh);
 }
 checks.splice(52,0,"s.v[offset]<=24&&s.v[offset+1]<=24&&s.v[offset+2]+s.v[offset+5]==232&&s.v[offset+3]<=232&&s.v[offset+4]<=24&&s.v[offset+4]+s.v[offset+5]==256-s.v[F_PAIR_1+3*k]");
 checks[54]=checks[54].replace("F_COPY_TARGET_CHECKS]==12","F_COPY_TARGET_CHECKS]==10").replace("F_COPY_TARGET_CLEARS]==3","F_COPY_TARGET_CLEARS]==1").replace("F_COPY_PRECLEAR_READBACKS]==3","F_COPY_PRECLEAR_READBACKS]==1&&s.v[F_COPY_BEFORE_READBACKS]==2&&s.v[F_PARTIAL_RECT_CHECKS]==3&&s.v[F_NONOVERLAP_RECT_SEQUENCE_VERIFIED]==1");
 const map={schema:1,description:"Batch90 same translated ARM64 context; one initial destination clear and three disjoint partial copies with nonzero source/destination offsets",checks:checks.map((expression,i)=>({id:i+1,expression})),nativeCheckpointOffset:3,expectedTraceLength:37,side:8,layers:2,readbackEpochs,expectedPaletteEpochs:epochs,pairIndices,layerSequence,rectangles,rectangleFields:["sourceX","sourceY","destinationX","destinationY","width","height"],copyMethod:"glCopyTexSubImage2D",drawFramebufferDuringCopy:0,initialDestinationClearCount:1,expectedRegionBytes:24,expectedOutsideBytes:232};
 equal(sites,map,"independently reconstructed source site map");
 assert(Object.keys(v).length===223&&v.contextCreated===1&&v.contextDestroyed===1,"single context and exact schema");
 return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,checkpointCount:41,events:37,readbacks:14,totalByteComparisons:3584,layerSequence,rectangles,expectedPaletteMatches:matches,paletteMatchMatrix:rows,epochHashes:hashes,pairMatches:pairs,regionMatches:regions.map(x=>x[0]),regionExpectedMatches:regions.map(x=>x[1]),outsidePriorMatches:regions.map(x=>x[2]),outsideExpectedMatches:regions.map(x=>x[3]),regionChangedBytes:regions.map(x=>x[4]),outsideChangedBytes:regions.map(x=>x[5]),uniqueDestinationPixelsCopied:18,originalDestinationPixelsRetained:46,initialClearCount:1,nonoverlapRectSequenceVerified:true,singleContextVerified:true,noArrayFboThroughoutVerified:true,shaderSamplesExact:true,initialDestinationExact:true,preCopyEpochsExact:true,partialCopiesExact:true,retainedSourcesExact:true,priorCopiesRetainedExact:true,copiedRegionsMatchSource:true,copiedRegionsExact:true,untouchedBytesPreserved:true,untouchedBytesExact:true,cumulativePartialRouteExact:true,directArrayPathTested:false,batch90ExactTextureLayersVerified:false,allOperationGuardsCompleted:true,retirementVerified:true,diagnosticCompleted:true,batch75AcceptanceRemainsFalse:true,batch76ExactAcceptanceRemainsFalse:true,batch77ExactAcceptanceRemainsFalse:true,batch78ExactAcceptanceRemainsFalse:true,batch79ExactAcceptanceRemainsFalse:true,batch80ExactAcceptanceRemainsFalse:true,batch81ExactAcceptanceRemainsFalse:true,batch82ExactAcceptanceRemainsFalse:true,batch83ExactAcceptanceRemainsFalse:true,batch84ExactAcceptanceRemainsFalse:true,batch85ExactAcceptanceRemainsFalse:true,batch86ExactAcceptanceRemainsFalse:true,batch87ExactAcceptanceRemainsFalse:true,batch88ExactAcceptanceRemainsFalse:true,batch89ExactAcceptanceRemainsFalse:true,translationCausationEstablished:false,rootCauseEstablished:false,nativeArm64RuntimeVerified:false,physicalGpuVerified:false,gameTextureLayerPathTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppTextureLayersPartialCopyControlArchiveNegatives(r,prior,sites,priorSites){
 let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x)),at=(x,path)=>path.reduce((v,k)=>v[k],x);
 const reject=(a,b,msg)=>{let err;try{verifyArmAppTextureLayersPartialCopyControlArchive(a,prior,b,priorSites)}catch(e){err=e}if(!err?.message.startsWith("ARM APP TEXTURE LAYERS PARTIAL COPY CONTROL: "))throw Error("mutation not rejected "+msg);rejected++};
 const trial=(path,mutate)=>{const a=clone(r);mutate(at(a,path));reject(a,sites,path.join("."));};
 const walk=(v,path)=>{
  if(v===null||typeof v!=="object")return;
  if(Array.isArray(v)){trial(path,a=>a.push(null));for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}}
  else{trial(path,a=>a.unexpectedRawField=1);for(const k of Object.keys(v))trial(path,a=>delete a[k]);}
  for(const [k,x] of Object.entries(v)){if(x!==null&&typeof x==="object")walk(x,[...path,k]);else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});}
 };walk(r,[]);
 trial(["aggregate"],a=>{a.batch90DirectArrayPathTested=true;a.batch90ExactTextureLayersVerified=true;});
 trial(["aggregate"],a=>{a.batch90CumulativePartialRouteExact=false;a.batch90StageExact.cumulativePartialRouteExact=false;});
 trial(["aggregate"],a=>{a.batch89ExactAcceptanceRemainsFalse=false;a.translationCausationEstablished=true;});
 trial(["aggregate"],a=>{a.nativeArm64Verified=true;a.nativeArmGuestBootVerified=true;});
 trial(["aggregate","application","native"],a=>{a.contextCreated=3;a.contextDestroyed=3;a.sameContextCycleChecks=0;});
 trial(["aggregate","application","native"],a=>{a.priorCopyReadbacks=0;a.firstCopyRetainedBeforeOverwriteMatches=0;});
 trial(["aggregate","application","native"],a=>{a.copyTargetClears=3;a.copyPreclearReadbacks=3;a.copyBeforeReadbacks=0;});
 trial(["aggregate","application","native"],a=>{a.cycle1RegionSourceMatches=6;a.cycle1RegionExpectedMatches=6;a.cycle1RegionChangedBytes=0;a.cycle1ChangedBytes=0;});
 trial(["aggregate","application","native"],a=>{a.cycle1OutsideChangedBytes=1;a.cycle1OutsidePriorMatches=231;a.cycle1OutsideExpectedMatches=231;a.cycle1ChangedBytes=19;});
 trial(["aggregate","application","native"],a=>{a.cycle1RegionSourceMatches=12;a.cycle1RegionExpectedMatches=12;});
 trial(["aggregate","application","native"],a=>a.rawPixels=[255,0,255,255]);
 trial(["oracleSelfTest"],a=>{a.labWrapperNameShadowRejected=false;});
 for(const change of [s=>s.layerSequence[1]=0,s=>s.expectedTraceLength=40,s=>s.readbackEpochs.reverse(),s=>s.checks[20].expression="true",s=>s.checks[21].expression="true",s=>s.checks[52].expression="true",s=>s.checks.pop(),s=>s.copyMethod="glBlitFramebuffer",s=>s.drawFramebufferDuringCopy=1,s=>s.rectangles[0][0]=0,s=>s.rectangles[1][2]=1,s=>s.rectangles[2][4]=4,s=>s.rectangles.reverse(),s=>s.rectangleFields.reverse(),s=>s.pairIndices[1]=[0,2],s=>s.expectedPaletteEpochs[7]=3,s=>s.initialDestinationClearCount=3,s=>s.expectedRegionBytes=256,s=>s.expectedOutsideBytes=0]){
  const bad=clone(sites);change(bad);reject(r,bad,"source map");
 }return rejected;
}

const armAppTextureLayersPartialCopyControlRecord=JSON.parse(readFileSync(new URL("./evidence/47686418557.json",import.meta.url),"utf8"));
const armAppTextureLayersPartialCopyControlSites=JSON.parse(readFileSync(new URL("./evidence/batch90-diagnostic-sites.json",import.meta.url),"utf8"));
const armAppTextureLayersPartialCopyControlArchive=verifyArmAppTextureLayersPartialCopyControlArchive(armAppTextureLayersPartialCopyControlRecord,armAppTextureLayersCopyAlternatingControlRecord,armAppTextureLayersPartialCopyControlSites,armAppTextureLayersCopyAlternatingControlSites);
const armAppTextureLayersPartialCopyControlNegatives=checkArmAppTextureLayersPartialCopyControlArchiveNegatives(armAppTextureLayersPartialCopyControlRecord,armAppTextureLayersCopyAlternatingControlRecord,armAppTextureLayersPartialCopyControlSites,armAppTextureLayersCopyAlternatingControlSites);

function verifyArmAppTextureLayersOverlapCopyControlArchive(r,prior,sites,priorSites){
 const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP TEXTURE LAYERS OVERLAP COPY CONTROL: "+msg)};
 const clone=x=>JSON.parse(JSON.stringify(x)),canonical=x=>x===null||typeof x!=="object"?x:Array.isArray(x)?x.map(canonical):Object.fromEntries(Object.keys(x).sort().map(k=>[k,canonical(x[k])]));
 const equal=(a,b,msg)=>assert(JSON.stringify(canonical(a))===JSON.stringify(canonical(b)),msg);
 const run=47688434385,sourceRevision="690de6dd02b8e047273dc98ebd11727144bacfcb";
 assert(prior.run===47686418557&&prior.aggregate.packageIdentity.elfMachine===183&&prior.aggregate.installedArm64AbiSelected===true&&prior.aggregate.batch90CumulativePartialRouteExact===true&&prior.aggregate.batch90SingleContextVerified===true&&prior.aggregate.batch90UntouchedBytesPreserved===true&&prior.aggregate.batch90DirectArrayPathTested===false&&prior.aggregate.batch90ExactTextureLayersVerified===false,"verified Batch90 baseline");
 const expected=clone(prior),a=expected.aggregate;
 Object.assign(expected,{run,job:146205199866,sourceRevision});
 for(const k of Object.keys(a).filter(k=>k.startsWith("batch90")))delete a[k];
 delete a.translatedArm64PartialCopyControlCompleted;
 Object.assign(a,{run:String(run),sourceRevision,evidenceKind:"owned_single_x86_64_app_translated_arm64_texture_layers_overlap_copy_control",batch90ExactAcceptanceRemainsFalse:true,translatedArm64OverlapCopyControlCompleted:true,batch91StageExact:{...prior.aggregate.batch90StageExact,overlapLastWriteExact:true,priorRegionsOutsideOverlapPreserved:true,priorRegionsOutsideOverlapExact:true},batch91CumulativePartialRouteExact:true,batch91SingleContextVerified:true,batch91UntouchedBytesPreserved:true,batch91CopiedRegionsExact:true,batch91OverlapLastWriteExact:true,batch91PriorRegionsOutsideOverlapPreserved:true,batch91DirectArrayPathTested:false,batch91ExactTextureLayersVerified:false,outcome:"translated_arm64_texture_layer_overlap_copy_completed_exact_route"});
 Object.assign(a.packageIdentity,{librarySha256:"fbd2e121bc508164f9d80db9710b607ebc2905e6b24409094e43f9c673f50eac",apkSha256:"6363b10221523ba09cddc3be824f9385e0d9de632e2146e28a1b9a87e6294c3e"});
 const v=clone(prior.aggregate.application.native);
 delete v.nonoverlapRectSequenceVerified;v.overlapRectSequenceVerified=1;
 const rectangles=[[2,1,1,1,3,2],[1,3,2,2,2,3],[4,4,3,2,3,2]],layerSequence=[0,1,0],epochs=[0,2,3,0,3,1,3,4,1,4,0,4,5,0];
 const palettes=[0,1].map(layer=>Array.from({length:64},(_,i)=>[16+112*layer+i%8,32+112*layer+Math.floor(i/8),48+128*layer+i,255]).flat());
 palettes.push(Array.from({length:64},()=>[255,0,255,255]).flat());
 const owner=Array(64).fill(-1),priorOwners=[],masks=[],overlapBytes=[],priorOutsideBytes=[];
 for(let k=0;k<3;k++){
  const [sx,sy,dx,dy,w,h]=rectangles[k],dst=palettes[2+k].slice(),mask=Array(64).fill(false);
  assert(Math.min(sx,sy,dx,dy)>0&&sx+w<=8&&sy+h<=8&&dx+w<=8&&dy+h<=8&&w*h===6,"nonzero bounded region");
  priorOwners.push(owner.slice());
  for(let y=0;y<h;y++)for(let x=0;x<w;x++){
   const d=(dy+y)*8+dx+x,s=(sy+y)*8+sx+x;
   mask[d]=true;
   for(let ch=0;ch<4;ch++)dst[d*4+ch]=palettes[layerSequence[k]][s*4+ch];
   owner[d]=k;
  }
  overlapBytes.push(4*mask.filter((hit,i)=>hit&&priorOwners[k][i]>=0).length);
  priorOutsideBytes.push(4*mask.filter((hit,i)=>!hit&&priorOwners[k][i]>=0).length);
  masks.push(mask);palettes.push(dst);
 }
 equal(overlapBytes,[0,8,8],"intentional overlap");
 equal(priorOutsideBytes,[0,16,32],"earlier regions outside overlap");
 assert(owner.filter(k=>k>=0).length===14&&palettes.every(p=>p.length===256&&!p.includes(165))&&palettes.slice(0,2).every(p=>new Set(Array.from({length:64},(_,i)=>p.slice(i*4,i*4+4).join(","))).size===64),"coordinate unique and sentinel distinct");
 const same=(x,y)=>x.reduce((n,b,i)=>n+(b===y[i]?1:0),0),hash=x=>x.reduce((h,b)=>Math.imul(h^b,16777619)>>>0,2166136261),images=epochs.map(p=>palettes[p]);
 const matches=images.map((p,i)=>same(p,palettes[epochs[i]])),rows=images.map(p=>palettes.map(q=>same(p,q))),hashes=images.map(hash);
 const pairIndices=priorSites.pairIndices,pairKeys=["cycle0FullSourceToDestinationMatches","cycle0BeforeToAfterMatches","cycle0SourceRetainedMatches","cycle1FullSourceToDestinationMatches","cycle1BeforeToAfterMatches","cycle1SourceRetainedMatches","cycle2FullSourceToDestinationMatches","cycle2BeforeToAfterMatches","cycle2SourceRetainedMatches","firstCopyRetainedBeforeOverwriteMatches","secondCopyRetainedBeforeOverwriteMatches","firstToSecondCopyMatches","secondToThirdCopyMatches","firstToThirdCopyMatches"],pairs=pairIndices.map(([x,y])=>same(images[x],images[y]));
 for(let i=0;i<14;i++){v["read"+i+"Matches"]=matches[i];v["read"+i+"Hash"]=hashes[i];v["read"+i+"SentinelBytes"]=0;for(let p=0;p<6;p++)v["read"+i+"Palette"+p+"Matches"]=rows[i][p];v[pairKeys[i]]=pairs[i];}
 const regions=[],overlaps=[],regionSuffix=["RegionSourceMatches","RegionExpectedMatches","OutsidePriorMatches","OutsideExpectedMatches","RegionChangedBytes","OutsideChangedBytes"],overlapSuffix=["OverlapSourceMatches","OverlapExpectedMatches","OverlapChangedBytes","PriorRegionOutsideMatches","PriorRegionOutsideExpectedMatches","PriorRegionOutsideChangedBytes"];
 for(let k=0;k<3;k++){
  const [sx,sy,dx,dy,w,h]=rectangles[k],sample=images[5*k],before=images[5*k+1],after=images[5*k+2],region=[0,0,0,0,0,0],overlap=[0,0,0,0,0,0];
  for(let i=0;i<256;i++){
   const pixel=i>>2,x=pixel%8,y=Math.floor(pixel/8),ch=i%4,old=priorOwners[k][pixel]>=0;
   if(masks[k][pixel]){
    const s=((sy+y-dy)*8+sx+x-dx)*4+ch;
    const fromSource=after[i]===sample[s],asExpected=after[i]===palettes[k+3][i],changed=after[i]!==before[i];
    region[0]+=fromSource;region[1]+=asExpected;region[4]+=changed;
    if(old){overlap[0]+=fromSource;overlap[1]+=asExpected;overlap[2]+=changed;}
   }else{
    const retained=after[i]===before[i],asExpected=after[i]===palettes[k+3][i];
    region[2]+=retained;region[3]+=asExpected;region[5]+=!retained;
    if(old){overlap[3]+=retained;overlap[4]+=asExpected;overlap[5]+=!retained;}
   }
  }
  regionSuffix.forEach((s,i)=>v["cycle"+k+s]=region[i]);
  overlapSuffix.forEach((s,i)=>v["cycle"+k+s]=overlap[i]);
  v["cycle"+k+"ChangedBytes"]=256-pairs[1+3*k];regions.push(region);overlaps.push(overlap);
  equal(region,[24,24,232,232,18,0],"region oracle");
  equal(overlap,[overlapBytes[k],overlapBytes[k],k===0?0:6,priorOutsideBytes[k],priorOutsideBytes[k],0],"overlap last-write and prior outside oracle");
  assert(region[4]+region[5]===v["cycle"+k+"ChangedBytes"],"region arithmetic");
 }
 a.application.native=v;
 delete expected.oracleSelfTest.coordinateUniqueSourcesAndDisjointPartialRectanglesRequired;
 Object.assign(expected.oracleSelfTest,{negativeControlsRejected:611,coordinateUniqueSourcesAndOverlappingPartialRectanglesRequired:true,staleOverlapAndPriorOutsideCorruptionFixturesVerified:true});
 equal(r,expected,"full aggregate and independently reconstructed overlapping epochs");
 const checks=priorSites.checks.map(x=>x.expression);
 checks[21]="overlapPixels==(epoch==3?0:2)";
 checks.splice(53,0,"overlapBytes==(k==0?0:8)&&priorOutsideBytes==16*k&&s.v[oo]<=overlapBytes&&s.v[oo+1]<=overlapBytes&&s.v[oo+2]<=overlapBytes&&s.v[oo+3]+s.v[oo+5]==priorOutsideBytes&&s.v[oo+4]<=priorOutsideBytes");
 checks[55]=checks[55].replace("F_NONOVERLAP_RECT_SEQUENCE_VERIFIED","F_OVERLAP_RECT_SEQUENCE_VERIFIED");
 const map={...clone(priorSites),description:"Batch91 same translated ARM64 context; one initial destination clear and overlapping nonzero-offset copies with last-write-wins",checks:checks.map((expression,i)=>({id:i+1,expression})),rectangles,overlapBytes,priorOutsideBytes,expectedOverlapChangedBytes:[0,6,6],uniqueDestinationPixelsCopied:14,originalDestinationPixelsRetained:50};
 equal(sites,map,"independently reconstructed source map");
 assert(Object.keys(v).length===241&&v.contextCreated===1&&v.contextDestroyed===1,"single context and exact schema");
 return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,checkpointCount:41,events:37,readbacks:14,totalByteComparisons:3584,layerSequence,rectangles,expectedPaletteMatches:matches,paletteMatchMatrix:rows,epochHashes:hashes,pairMatches:pairs,regionMatches:regions.map(x=>x[0]),regionExpectedMatches:regions.map(x=>x[1]),outsidePriorMatches:regions.map(x=>x[2]),outsideExpectedMatches:regions.map(x=>x[3]),regionChangedBytes:regions.map(x=>x[4]),outsideChangedBytes:regions.map(x=>x[5]),overlapBytes,overlapSourceMatches:overlaps.map(x=>x[0]),overlapExpectedMatches:overlaps.map(x=>x[1]),overlapChangedBytes:overlaps.map(x=>x[2]),priorOutsideBytes,priorOutsideMatches:overlaps.map(x=>x[3]),priorOutsideExpectedMatches:overlaps.map(x=>x[4]),priorOutsideChangedBytes:overlaps.map(x=>x[5]),uniqueDestinationPixelsCopied:owner.filter(k=>k>=0).length,originalDestinationPixelsRetained:owner.filter(k=>k<0).length,initialClearCount:1,overlapRectSequenceVerified:true,singleContextVerified:true,noArrayFboThroughoutVerified:true,...a.batch91StageExact,directArrayPathTested:false,batch91ExactTextureLayersVerified:false,allOperationGuardsCompleted:true,retirementVerified:true,diagnosticCompleted:true,batch75AcceptanceRemainsFalse:true,...Object.fromEntries(Array.from({length:15},(_,i)=>["batch"+(76+i)+"ExactAcceptanceRemainsFalse",true])),translationCausationEstablished:false,rootCauseEstablished:false,nativeArm64RuntimeVerified:false,physicalGpuVerified:false,gameTextureLayerPathTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppTextureLayersOverlapCopyControlArchiveNegatives(r,prior,sites,priorSites){
 let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x)),at=(x,path)=>path.reduce((v,k)=>v[k],x);
 const reject=(a,b,msg)=>{let err;try{verifyArmAppTextureLayersOverlapCopyControlArchive(a,prior,b,priorSites)}catch(e){err=e}if(!err?.message.startsWith("ARM APP TEXTURE LAYERS OVERLAP COPY CONTROL: "))throw Error("mutation not rejected "+msg);rejected++};
 const trial=(path,mutate)=>{const a=clone(r);mutate(at(a,path));reject(a,sites,path.join("."));};
 const walk=(v,path)=>{
  if(v===null||typeof v!=="object")return;
  if(Array.isArray(v)){trial(path,a=>a.push(null));for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}}
  else{trial(path,a=>a.unexpectedRawField=1);for(const k of Object.keys(v))trial(path,a=>delete a[k]);}
  for(const [k,x] of Object.entries(v)){if(x!==null&&typeof x==="object")walk(x,[...path,k]);else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});}
 };walk(r,[]);
 trial(["aggregate"],a=>{a.batch91DirectArrayPathTested=true;a.batch91ExactTextureLayersVerified=true;});
 trial(["aggregate"],a=>{a.batch91CumulativePartialRouteExact=false;a.batch91StageExact.cumulativePartialRouteExact=false;});
 trial(["aggregate"],a=>{a.batch90ExactAcceptanceRemainsFalse=false;a.translationCausationEstablished=true;});
 trial(["aggregate"],a=>{a.nativeArm64Verified=true;a.nativeArmGuestBootVerified=true;});
 trial(["aggregate","application","native"],a=>{a.contextCreated=3;a.contextDestroyed=3;a.sameContextCycleChecks=0;});
 trial(["aggregate","application","native"],a=>{a.priorCopyReadbacks=0;a.firstCopyRetainedBeforeOverwriteMatches=0;});
 trial(["aggregate","application","native"],a=>{a.copyTargetClears=3;a.copyPreclearReadbacks=3;a.copyBeforeReadbacks=0;});
 trial(["aggregate","application","native"],a=>{a.cycle1OverlapSourceMatches=2;a.cycle1OverlapExpectedMatches=2;a.cycle1OverlapChangedBytes=0;a.cycle1RegionSourceMatches=18;a.cycle1RegionExpectedMatches=18;a.cycle1RegionChangedBytes=12;a.cycle1ChangedBytes=12;});
 trial(["aggregate","application","native"],a=>{a.cycle1PriorRegionOutsideMatches=15;a.cycle1PriorRegionOutsideExpectedMatches=15;a.cycle1PriorRegionOutsideChangedBytes=1;a.cycle1OutsideChangedBytes=1;a.cycle1OutsidePriorMatches=231;a.cycle1OutsideExpectedMatches=231;a.cycle1ChangedBytes=19;});
 trial(["aggregate","application","native"],a=>{a.cycle2OverlapExpectedMatches=0;a.cycle2OverlapChangedBytes=0;});
 trial(["aggregate","application","native"],a=>{a.overlapRectSequenceVerified=0;a.nonoverlapRectSequenceVerified=1;});
 trial(["aggregate","application","native"],a=>a.rawPixels=[255,0,255,255]);
 trial(["oracleSelfTest"],a=>{a.labWrapperNameShadowRejected=false;});
 trial(["oracleSelfTest"],a=>{a.staleOverlapAndPriorOutsideCorruptionFixturesVerified=false;});
 for(const change of [s=>s.layerSequence[1]=0,s=>s.expectedTraceLength=40,s=>s.readbackEpochs.reverse(),s=>s.checks[20].expression="true",s=>s.checks[21].expression="true",s=>s.checks[53].expression="true",s=>s.checks.pop(),s=>s.copyMethod="glBlitFramebuffer",s=>s.drawFramebufferDuringCopy=1,s=>s.rectangles[0][0]=0,s=>s.rectangles[1][2]=5,s=>s.rectangles[2][4]=4,s=>s.rectangles.reverse(),s=>s.rectangleFields.reverse(),s=>s.pairIndices[1]=[0,2],s=>s.expectedPaletteEpochs[7]=3,s=>s.initialDestinationClearCount=3,s=>s.expectedRegionBytes=256,s=>s.expectedOutsideBytes=0,s=>s.overlapBytes=[0,0,0],s=>s.priorOutsideBytes=[0,24,48],s=>s.expectedOverlapChangedBytes=[0,8,8],s=>s.uniqueDestinationPixelsCopied=18,s=>s.originalDestinationPixelsRetained=46]){
  const bad=clone(sites);change(bad);reject(r,bad,"source map");
 }return rejected;
}

const armAppTextureLayersOverlapCopyControlRecord=JSON.parse(readFileSync(new URL("./evidence/47688434385.json",import.meta.url),"utf8"));
const armAppTextureLayersOverlapCopyControlSites=JSON.parse(readFileSync(new URL("./evidence/batch91-diagnostic-sites.json",import.meta.url),"utf8"));
const armAppTextureLayersOverlapCopyControlArchive=verifyArmAppTextureLayersOverlapCopyControlArchive(armAppTextureLayersOverlapCopyControlRecord,armAppTextureLayersPartialCopyControlRecord,armAppTextureLayersOverlapCopyControlSites,armAppTextureLayersPartialCopyControlSites);
const armAppTextureLayersOverlapCopyControlNegatives=checkArmAppTextureLayersOverlapCopyControlArchiveNegatives(armAppTextureLayersOverlapCopyControlRecord,armAppTextureLayersPartialCopyControlRecord,armAppTextureLayersOverlapCopyControlSites,armAppTextureLayersPartialCopyControlSites);

function verifyArmAppTextureLayersDualPartialCopyControlArchive(r,prior,priorSites,control,controlSites,sites){
 const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP TEXTURE LAYERS DUAL PARTIAL COPY CONTROL: "+msg)};
 const clone=x=>JSON.parse(JSON.stringify(x)),canonical=x=>x===null||typeof x!=="object"?x:Array.isArray(x)?x.map(canonical):Object.fromEntries(Object.keys(x).sort().map(k=>[k,canonical(x[k])]));
 const equal=(a,b,msg)=>assert(JSON.stringify(canonical(a))===JSON.stringify(canonical(b)),msg);
 const run=47691521522,sourceRevision="154cee65af65112dd857ebde89e1ca1a00b61145";
 assert(prior.run===47683361865&&prior.aggregate.packageIdentity.elfMachine===183&&prior.aggregate.installedArm64AbiSelected===true&&prior.aggregate.batch89AlternatingRouteExact===true&&prior.aggregate.batch89SingleContextVerified===true&&prior.aggregate.batch89DirectReadsExact===false&&prior.aggregate.batch89ArrayCopiesMatchDirectReads===true&&prior.aggregate.batch89ExactTextureLayersVerified===false,"verified Batch89 full dual baseline");
 assert(control.run===47686418557&&control.aggregate.batch90CumulativePartialRouteExact===true&&control.aggregate.batch90SingleContextVerified===true&&control.aggregate.batch90DirectArrayPathTested===false&&control.aggregate.batch90ExactTextureLayersVerified===false,"verified Batch90 coordinate control");
 const expected=clone(prior),a=expected.aggregate;
 Object.assign(expected,{run,job:146214877011,sourceRevision});
 for(const k of Object.keys(a).filter(k=>k.startsWith("batch89")))delete a[k];
 delete a.translatedArm64DualCopyControlCompleted;
 Object.assign(a,{run:String(run),sourceRevision,evidenceKind:"owned_single_x86_64_app_translated_arm64_texture_layers_dual_partial_copy_control",batch89ExactAcceptanceRemainsFalse:true,batch90ExactAcceptanceRemainsFalse:true,batch91ExactAcceptanceRemainsFalse:true,translatedArm64DualPartialCopyControlCompleted:true,batch92StageExact:{shaderSamplesExact:true,shaderBeforeEpochsExact:true,shaderCopiesExact:true,retainedSourcesExact:true,priorCopiesRetainedExact:true,directReadsExact:false,arrayInitialDestinationExact:true,arrayBeforeEpochsExact:false,arrayCopiesExact:false,arrayRegionsMatchDirectReads:true,arrayRegionsExact:false,arrayOutsidePreserved:true,shaderRegionsExact:true,shaderOutsidePreserved:true,alternatingRouteExact:true,combinedReadCopyExact:false},batch92AlternatingRouteExact:true,batch92SingleContextVerified:true,batch92DirectReadsExact:false,batch92ArrayCopiesExact:false,batch92ArrayRegionsMatchDirectReads:true,batch92ArrayRegionsExact:false,batch92ArrayOutsidePreserved:true,batch92ShaderRegionsExact:true,batch92ShaderOutsidePreserved:true,batch92CombinedReadCopyExact:false,batch92DirectArrayPathTested:true,batch92ExactTextureLayersVerified:false,outcome:"translated_arm64_texture_layer_dual_partial_copy_completed_direct_or_route_mismatch"});
 a.publicSdkInventory.availableGiBAtStart=83;
 Object.assign(a.packageIdentity,{librarySha256:"92f31501bd31c5f4c88fe65c3ad943959ee29a15e6bd1d93763c262d081cf5af",apkSha256:"c9f10a39ab96ddea2d49fb5851bb2eccc1c54e019856f9c13c53262be96ed008"});
 const v=clone(prior.aggregate.application.native);
 for(const k of Object.keys(v))if(/^read\d/.test(k)||/SourceToCopyMatches|PreclearToCopyMatches|DirectToArrayCopyMatches|ArrayCopyToShaderMatches/.test(k))delete v[k];
 Object.assign(v,{copyTargetTexturesCreated:2,copyTargetChecks:18,copyTargetClears:2,copyPreclearReadbacks:2,copyBeforeReadbacks:4,partialRectChecks:6,separateDestinationsVerified:1,glObjectsDeleted:12});
 const rectangles=[[2,1,1,1,3,2],[1,3,5,1,2,3],[4,4,2,5,3,2]],layerSequence=[0,1,0],epochs=[0,2,3,0,2,3,0,3,1,3,4,1,3,4,1,4,0,4,5,0,4,5,0],observedEpochs=[0,2,3,0,2,3,0,3,0,3,6,1,3,4,1,4,0,6,7,0,4,5,0];
 equal(rectangles,controlSites.rectangles,"Batch90 geometry unchanged");
 const palettes=[0,1].map(layer=>Array.from({length:64},(_,i)=>[16+112*layer+i%8,32+112*layer+Math.floor(i/8),48+128*layer+i,255]).flat());
 palettes.push(Array.from({length:64},()=>[255,0,255,255]).flat());
 const occupied=new Set(),masks=[];
 function apply(dst,k,layer){
  const [sx,sy,dx,dy,w,h]=rectangles[k],out=dst.slice();
  for(let y=0;y<h;y++)for(let x=0;x<w;x++)for(let ch=0;ch<4;ch++)out[((dy+y)*8+dx+x)*4+ch]=palettes[layer][((sy+y)*8+sx+x)*4+ch];
  return out;
 }
 for(let k=0;k<3;k++){
  const [sx,sy,dx,dy,w,h]=rectangles[k],mask=[];
  assert(Math.min(sx,sy,dx,dy)>0&&sx+w<=8&&sy+h<=8&&dx+w<=8&&dy+h<=8&&w*h===6,"nonzero bounded region");
  for(let y=0;y<h;y++)for(let x=0;x<w;x++){
   const d=(dy+y)*8+dx+x;assert(!occupied.has(d),"disjoint destination");occupied.add(d);mask.push(d);
  }
  masks.push(mask);palettes.push(apply(palettes[k+2],k,layerSequence[k]));
 }
 palettes.push(apply(palettes[3],1,0));palettes.push(apply(palettes[6],2,0));
 assert(occupied.size===18&&palettes.every(p=>p.length===256&&!p.includes(165))&&palettes.slice(0,2).every(p=>new Set(Array.from({length:64},(_,i)=>p.slice(i*4,i*4+4).join(","))).size===64),"coordinate unique and sentinel distinct");
 const same=(x,y)=>x.reduce((n,b,i)=>n+(b===y[i]?1:0),0),hash=x=>x.reduce((h,b)=>Math.imul(h^b,16777619)>>>0,2166136261),images=observedEpochs.map(p=>palettes[p]);
 const matches=images.map((p,i)=>same(p,palettes[epochs[i]])),rows=images.map(p=>palettes.map(q=>same(p,q))),hashes=images.map(hash);
 const pairIndices=priorSites.pairIndices;
 const pairKeys=["cycle0FullSourceToDestinationMatches","cycle0BeforeToAfterMatches","cycle0SourceRetainedMatches","cycle1FullSourceToDestinationMatches","cycle1BeforeToAfterMatches","cycle1SourceRetainedMatches","cycle2FullSourceToDestinationMatches","cycle2BeforeToAfterMatches","cycle2SourceRetainedMatches","firstCopyRetainedBeforeOverwriteMatches","secondCopyRetainedBeforeOverwriteMatches","firstToSecondCopyMatches","secondToThirdCopyMatches","firstToThirdCopyMatches","cycle0DirectToShaderMatches","cycle1DirectToShaderMatches","cycle2DirectToShaderMatches",...[0,1,2].flatMap(k=>["cycle"+k+"FullDirectToDestinationMatches","cycle"+k+"ArrayBeforeToAfterMatches","cycle"+k+"FullArrayDestinationToShaderSourceMatches"])],pairs=pairIndices.map(([x,y])=>same(images[x],images[y]));
 for(let i=0;i<23;i++){v["read"+i+"Matches"]=matches[i];v["read"+i+"Hash"]=hashes[i];v["read"+i+"SentinelBytes"]=0;for(let p=0;p<8;p++)v["read"+i+"Palette"+p+"Matches"]=rows[i][p];}
 pairKeys.forEach((k,i)=>v[k]=pairs[i]);
 const regions=[[],[]],regionSuffix=["RegionSourceMatches","RegionExpectedMatches","RegionOtherLayerMatches","OutsidePriorMatches","OutsideExpectedMatches","RegionChangedBytes","OutsideChangedBytes"];
 for(let k=0;k<3;k++){
  const [sx,sy,dx,dy,w,h]=rectangles[k];
  for(let route=0;route<2;route++){
   const first=8*k+3*route,sample=images[first],before=images[first+1],after=images[first+2],region=[0,0,0,0,0,0,0];
   for(let i=0;i<256;i++){
    const pix=i>>2,x=pix%8,y=Math.floor(pix/8),ch=i%4;
    if(masks[k].includes(pix)){
     const s=((sy+y-dy)*8+sx+x-dx)*4+ch;
     region[0]+=after[i]===sample[s];region[1]+=after[i]===palettes[k+3][i];region[2]+=after[i]===palettes[1-layerSequence[k]][s];region[5]+=after[i]!==before[i];
    }else{region[3]+=after[i]===before[i];region[4]+=after[i]===palettes[k+3][i];region[6]+=after[i]!==before[i];}
   }
   const expectedRegion=route===0&&k===1?[24,6,24,232,232,18,0]:route===0&&k===2?[24,24,6,232,214,18,0]:[24,24,6,232,232,18,0];
   equal(region,expectedRegion,"independent region oracle");
   regionSuffix.forEach((s,i)=>v["cycle"+k+(route?"Shader":"Array")+s]=region[i]);
   const changed=256-pairs[route?3*k+1:18+3*k];v["cycle"+k+(route?"":"Array")+"ChangedBytes"]=changed;
   assert(region[5]+region[6]===changed,"region arithmetic");regions[route].push(region);
  }
 }
 const shaderIndices=[3,4,5,6,7,11,12,13,14,15,19,20,21,22],arrayIndices=[0,1,2,8,9,10,16,17,18];
 assert(shaderIndices.every((i,j)=>matches[i]===control.aggregate.application.native["read"+j+"Matches"]&&hashes[i]===control.aggregate.application.native["read"+j+"Hash"]&&rows[i].slice(0,6).every((n,p)=>n===control.aggregate.application.native["read"+j+"Palette"+p+"Matches"])), "all 14 Batch90 shader read observations retained");
 for(let i=0;i<14;i++)assert(pairs[i]===control.aggregate.application.native[pairKeys[i]],"Batch90 shader pair retained");
 a.application.native=v;
 delete expected.oracleSelfTest.freshPreclearsAndPriorCopyRetentionRequired;
 Object.assign(expected.oracleSelfTest,{negativeControlsRejected:934,twoInitialClearsAndSeparateDestinationHistoriesRequired:true,coordinateUniqueDisjointPartialRectanglesRequired:true,wrongLayerOffsetNoOpAndOutsideCorruptionFixturesVerified:true,labWrapperNameShadowRejected:true,rgbaChannelDomainExpansionRejected:true});
 equal(r,expected,"full aggregate and independently reconstructed intended and alias epochs");
 const checks=priorSites.checks.map(x=>x.expression);
 checks[11]="readIndex>=0&&readIndex<23&&epoch>=0&&epoch<8";
 checks[19]="epoch==2&&s->v[F_COPY_TARGET_CLEARS]<2";
 checks[20]="(layer==-1||layer==0||layer==1)&&epoch>=3&&epoch<=5&&s->v[F_COPIES]==2*(epoch-3)+(layer<0?1:0)";
 checks.splice(21,0,"(layer<0||layer==r.layer)&&r.sx>0&&r.sy>0&&r.dx>0&&r.dy>0&&r.w>0&&r.h>0&&r.sx+r.w<=SIDE&&r.sy+r.h<=SIDE&&r.dx+r.w<=SIDE&&r.dy+r.h<=SIDE&&r.w*r.h*4==24","r.dx+r.w<=p.dx||p.dx+p.w<=r.dx||r.dy+r.h<=p.dy||p.dy+p.h<=r.dy");
 checks[39]=checks[39].replace("textures[1]!=textures[2]&&fb[0]!=0","textures[1]!=textures[2]&&textures[3]!=0&&textures[3]!=textures[0]&&textures[3]!=textures[1]&&textures[3]!=textures[2]&&fb[0]!=0");
 checks.splice(50,0,"copyDest!=arrayCopyDest&&fb[1]!=fb[3]&&glIsFramebuffer(fb[1])&&glIsFramebuffer(fb[3])");
 for(let k=0;k<3;k++){
  const cycle=51+3*k,beforeShader=53+3*k;
  checks[cycle]=checks[cycle].replace("!glIsFramebuffer(fb[1])","glIsFramebuffer(fb[1])").replace(`s.v[F_COPIES]==${2*k}`,`s.v[F_COPIES]==${2*k}&&s.v[F_PARTIAL_RECT_CHECKS]==${2*k}&&s.v[F_COPY_TARGET_CLEARS]==${k===0?0:2}&&s.v[F_COPY_BEFORE_READBACKS]==${Math.max(0,2*(k-1))}&&s.v[F_SEPARATE_DESTINATIONS_VERIFIED]==1`);
  checks[beforeShader]=checks[beforeShader].replace(`s.v[F_COPY_PRECLEAR_READBACKS]==${2*k+1}`,`s.v[F_COPY_PRECLEAR_READBACKS]==${k===0?1:2}&&s.v[F_COPY_BEFORE_READBACKS]==${k===0?0:2*k-1}&&s.v[F_PARTIAL_RECT_CHECKS]==${2*k+1}`).replaceAll("==fb[3]","==fb[1]");
 }
 checks.splice(60,0,"s.v[offset]<=24&&s.v[offset+1]<=24&&s.v[offset+2]<=24&&s.v[offset+3]+s.v[offset+6]==232&&s.v[offset+4]<=232&&s.v[offset+5]<=24&&s.v[offset+5]+s.v[offset+6]==256-s.v[F_PAIR_0+pairIndex]");
 checks[61]=checks[61].replace("!glIsFramebuffer(fb[1])","glIsFramebuffer(fb[1])");
 checks[62]=checks[62].replace("F_COPY_TARGET_TEXTURES_CREATED]==1","F_COPY_TARGET_TEXTURES_CREATED]==2").replace("F_COPY_TARGET_CHECKS]==21","F_COPY_TARGET_CHECKS]==18").replace("F_COPY_TARGET_CLEARS]==6","F_COPY_TARGET_CLEARS]==2").replace("F_COPY_PRECLEAR_READBACKS]==6","F_COPY_PRECLEAR_READBACKS]==2&&s.v[F_COPY_BEFORE_READBACKS]==4&&s.v[F_PARTIAL_RECT_CHECKS]==6&&s.v[F_SEPARATE_DESTINATIONS_VERIFIED]==1");
 checks[66]=checks[66].replace("!glIsTexture(copyDest)&&!glIsVertexArray","!glIsTexture(copyDest)&&!glIsTexture(arrayCopyDest)&&!glIsVertexArray");
 const map={schema:1,description:"Batch92 same translated ARM64 context; independent accumulating direct array-layer and shader-source nonzero disjoint partial copies",checks:checks.map((expression,i)=>({id:i+1,expression})),nativeCheckpointOffset:3,expectedTraceLength:46,side:8,layers:2,readbackEpochs:["directArray0","arrayInitialDestination","arrayPartial0","sample0","shaderInitialDestination","shaderPartial0","source0Retained","shaderPartial0BeforeNextDraw","directArray1","arrayBeforePartial1","arrayPartial1","sample1","shaderBeforePartial1","shaderPartial1","source1Retained","shaderPartial1BeforeNextDraw","directArray0Again","arrayBeforePartial2","arrayPartial2","sample0Again","shaderBeforePartial2","shaderPartial2","source0AgainRetained"],expectedPaletteEpochs:epochs,pairIndices,layerSequence,directReadIndices:[0,8,16],shaderReadIndices:[3,11,19],arrayPreclearIndices:[1,9,17],arrayCopyIndices:[2,10,18],shaderBeforeIndices:[4,12,20],shaderCopyIndices:[5,13,21],rectangles,rectangleFields:["sourceX","sourceY","destinationX","destinationY","width","height"],aliasPaletteEpochs:[6,7],copyMethod:"glCopyTexSubImage2D",drawFramebufferDuringCopy:0,initialDestinationClearCount:2,expectedRegionBytes:24,expectedOutsideBytes:232,separateDestinationCount:2};
 equal(sites,map,"independently reconstructed source map");
 assert(Object.keys(v).length===391&&v.contextCreated===1&&v.contextDestroyed===1,"single context and exact schema");
 return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,checkpointCount:50,events:46,readbacks:23,totalByteComparisons:5888,expectedBytesMatched:matches.reduce((n,x)=>n+x,0),shaderBytesMatched:shaderIndices.reduce((n,i)=>n+matches[i],0),shaderByteComparisons:3584,arrayBytesMatched:arrayIndices.reduce((n,i)=>n+matches[i],0),arrayByteComparisons:2304,layerSequence,rectangles,expectedPaletteEpochs:epochs,observedPaletteEpochs:observedEpochs,expectedPaletteMatches:matches,paletteMatchMatrix:rows,epochHashes:hashes,pairMatches:pairs,regionFields:regionSuffix,arrayRegionCounts:regions[0],shaderRegionCounts:regions[1],middleDirectReadMatchesOtherLayer:256,middleArrayRegionMatchesOtherLayer:24,returnArrayOutsideExpectedMatches:214,uniqueDestinationPixelsPerRoute:18,originalDestinationPixelsRetainedPerRoute:46,initialClearCount:2,separateDestinationsVerified:true,singleContextVerified:true,...a.batch92StageExact,directArrayPathTested:true,batch92ExactTextureLayersVerified:false,allOperationGuardsCompleted:true,retirementVerified:true,diagnosticCompleted:true,batch75AcceptanceRemainsFalse:true,...Object.fromEntries(Array.from({length:16},(_,i)=>["batch"+(76+i)+"ExactAcceptanceRemainsFalse",true])),translationCausationEstablished:false,rootCauseEstablished:false,nativeArm64RuntimeVerified:false,physicalGpuVerified:false,gameTextureLayerPathTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppTextureLayersDualPartialCopyControlArchiveNegatives(r,prior,priorSites,control,controlSites,sites){
 let rejected=0;const clone=x=>JSON.parse(JSON.stringify(x)),at=(x,path)=>path.reduce((v,k)=>v[k],x);
 const reject=(a,b,msg)=>{let err;try{verifyArmAppTextureLayersDualPartialCopyControlArchive(a,prior,priorSites,control,controlSites,b)}catch(e){err=e}if(!err?.message.startsWith("ARM APP TEXTURE LAYERS DUAL PARTIAL COPY CONTROL: "))throw Error("mutation not rejected "+msg);rejected++};
 const trial=(path,mutate)=>{const a=clone(r);mutate(at(a,path));reject(a,sites,path.join("."));};
 const walk=(v,path)=>{
  if(v===null||typeof v!=="object")return;
  if(Array.isArray(v)){trial(path,a=>a.push(null));for(let i=0;i<v.length;i++){trial(path,a=>a.splice(i,1));if(i+1<v.length&&JSON.stringify(v[i])!==JSON.stringify(v[i+1]))trial(path,a=>{[a[i],a[i+1]]=[a[i+1],a[i]]});}}
  else{trial(path,a=>a.unexpectedRawField=1);for(const k of Object.keys(v))trial(path,a=>delete a[k]);}
  for(const [k,x] of Object.entries(v)){if(x!==null&&typeof x==="object")walk(x,[...path,k]);else trial(path,a=>{a[k]=x===null?0:typeof x==="boolean"?!x:typeof x==="number"?x+1:x+"-mutated"});}
 };walk(r,[]);
 trial(["aggregate"],a=>{a.batch92DirectReadsExact=true;a.batch92ArrayCopiesExact=true;a.batch92CombinedReadCopyExact=true;a.batch92ExactTextureLayersVerified=true;});
 trial(["aggregate"],a=>{a.batch92AlternatingRouteExact=false;a.batch92StageExact.alternatingRouteExact=false;});
 trial(["aggregate"],a=>{a.batch91ExactAcceptanceRemainsFalse=false;a.translationCausationEstablished=true;});
 trial(["aggregate"],a=>{a.nativeArm64Verified=true;a.nativeArmGuestBootVerified=true;});
 trial(["aggregate","application","native"],a=>{a.contextCreated=3;a.contextDestroyed=3;a.sameContextCycleChecks=0;});
 trial(["aggregate","application","native"],a=>{a.copyTargetTexturesCreated=1;a.separateDestinationsVerified=0;});
 trial(["aggregate","application","native"],a=>{a.copyTargetClears=6;a.copyPreclearReadbacks=6;a.copyBeforeReadbacks=0;});
 trial(["aggregate","application","native"],a=>{a.cycle1ArrayRegionSourceMatches=6;a.cycle1ArrayRegionExpectedMatches=6;a.cycle1ArrayRegionChangedBytes=0;a.cycle1ArrayChangedBytes=0;});
 trial(["aggregate","application","native"],a=>{a.cycle1ArrayRegionSourceMatches=12;a.cycle1ArrayRegionExpectedMatches=12;a.cycle1ArrayRegionOtherLayerMatches=6;});
 trial(["aggregate","application","native"],a=>{a.cycle1ArrayOutsidePriorMatches=231;a.cycle1ArrayOutsideExpectedMatches=231;a.cycle1ArrayOutsideChangedBytes=1;a.cycle1ArrayChangedBytes=19;});
 trial(["aggregate","application","native"],a=>{a.cycle2ArrayOutsideExpectedMatches=232;a.read17Matches=256;a.read18Matches=256;});
 trial(["aggregate","application","native"],a=>{a.cycle1ShaderRegionExpectedMatches=6;a.read11Matches=64;a.read13Matches=238;});
 trial(["aggregate","application","native"],a=>a.rawPixels=[255,0,255,255]);
 trial(["oracleSelfTest"],a=>{a.labWrapperNameShadowRejected=false;});
 trial(["oracleSelfTest"],a=>{a.rgbaChannelDomainExpansionRejected=false;});
 for(const change of [s=>s.layerSequence[1]=0,s=>s.expectedTraceLength=40,s=>s.readbackEpochs.reverse(),s=>s.checks[21].expression="true",s=>s.checks[22].expression="true",s=>s.checks[50].expression="true",s=>s.checks[56].expression=s.checks[56].expression.replace("F_COPIES]==3","F_COPIES]==6"),s=>s.checks[60].expression="true",s=>s.checks.pop(),s=>s.copyMethod="glBlitFramebuffer",s=>s.drawFramebufferDuringCopy=1,s=>s.rectangles[0][0]=0,s=>s.rectangles[1][2]=1,s=>s.rectangles[2][4]=4,s=>s.rectangles.reverse(),s=>s.rectangleFields.reverse(),s=>s.pairIndices[1]=[0,2],s=>s.expectedPaletteEpochs[8]=0,s=>s.initialDestinationClearCount=6,s=>s.expectedRegionBytes=256,s=>s.expectedOutsideBytes=0,s=>s.separateDestinationCount=1,s=>s.aliasPaletteEpochs=[4,5],s=>s.arrayCopyIndices=s.shaderCopyIndices]){
  const bad=clone(sites);change(bad);reject(r,bad,"source map");
 }return rejected;
}

const armAppTextureLayersDualPartialCopyControlRecord=JSON.parse(readFileSync(new URL("./evidence/47691521522.json",import.meta.url),"utf8"));
const armAppTextureLayersDualPartialCopyControlSites=JSON.parse(readFileSync(new URL("./evidence/batch92-diagnostic-sites.json",import.meta.url),"utf8"));
const armAppTextureLayersDualPartialCopyControlArchive=verifyArmAppTextureLayersDualPartialCopyControlArchive(armAppTextureLayersDualPartialCopyControlRecord,armAppTextureLayersDualCopyControlRecord,armAppTextureLayersDualCopyControlSites,armAppTextureLayersPartialCopyControlRecord,armAppTextureLayersPartialCopyControlSites,armAppTextureLayersDualPartialCopyControlSites);
const armAppTextureLayersDualPartialCopyControlNegatives=checkArmAppTextureLayersDualPartialCopyControlArchiveNegatives(armAppTextureLayersDualPartialCopyControlRecord,armAppTextureLayersDualCopyControlRecord,armAppTextureLayersDualCopyControlSites,armAppTextureLayersPartialCopyControlRecord,armAppTextureLayersPartialCopyControlSites,armAppTextureLayersDualPartialCopyControlSites);

function verifyArmAppTextureLayersFixedFboPartialCopyControlArchive(r,prior,priorSites,sites){
 const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP TEXTURE LAYERS FIXED FBO PARTIAL COPY CONTROL: "+msg)};
 const clone=x=>JSON.parse(JSON.stringify(x)),canonical=x=>x===null||typeof x!=="object"?x:Array.isArray(x)?x.map(canonical):Object.fromEntries(Object.keys(x).sort().map(k=>[k,canonical(x[k])]));
 const equal=(a,b,msg)=>assert(JSON.stringify(canonical(a))===JSON.stringify(canonical(b)),msg);
 assert(prior.run===47691521522&&prior.aggregate.batch92AlternatingRouteExact===true&&prior.aggregate.batch92DirectReadsExact===false&&prior.aggregate.batch92ExactTextureLayersVerified===false,"verified Batch92 coordinate and alias baseline");
 const expected=clone(prior),a=expected.aggregate,run=47695617975,sourceRevision="b2aafb575591e6babedd6d7c8379f73a2f96bb9d";
 Object.assign(expected,{run,job:146227782409,sourceRevision});
 for(const key of Object.keys(a).filter(k=>k.startsWith("batch92"))){a[key.replace("batch92","batch93")]=a[key];delete a[key];}
 delete a.translatedArm64DualPartialCopyControlCompleted;
 Object.assign(a,{run:String(run),sourceRevision,evidenceKind:"owned_single_x86_64_app_translated_arm64_texture_layers_fixed_fbo_partial_copy_control",nativeLayerAttachmentSwitchingVerified:false,batch92ExactAcceptanceRemainsFalse:true,translatedArm64FixedFboPartialCopyControlCompleted:true,batch93FixedLayerFbosVerified:true,outcome:"translated_arm64_texture_layer_fixed_fbo_partial_copy_completed_direct_or_route_mismatch"});
 Object.assign(a.packageIdentity,{librarySha256:"fb23a2df3904289de646aa20f71e9cfda9c1dd7d65d1884f4ba9e9d17e96da2f",apkSha256:"25054470bfb9e3ce08a3125172fe07bad073df4770c053b72dd8287491048a7d"});
 const v=a.application.native;delete v.reusedLayerFboReadSequenceVerified;
 Object.assign(v,{framebufferNamesGenerated:5,layerAttachments:2,layerTargetChecks:5,glObjectsDeleted:13,fixedLayerFboReadSequenceVerified:1});
 delete expected.oracleSelfTest.reusedArrayFboReadBeforeEachShaderRequired;
 Object.assign(expected.oracleSelfTest,{negativeControlsRejected:939,fixedArrayFboReadBeforeEachShaderRequired:true,preattachedFboOrderAndNoReattachMutationRejected:true});
 equal(r,expected,"all measured fields and Batch92 independently verified coordinate/alias values");
 const map=clone(priorSites),checks=map.checks.map(x=>x.expression);
 checks[39]+="&&fb[4]!=0&&fb[4]!=fb[0]&&fb[4]!=fb[1]&&fb[4]!=fb[2]&&fb[4]!=fb[3]";
 checks[49]+="&&!glIsFramebuffer(fb[4])";
 for(let i=0;i<3;i++){
  const c=51+3*i,d=52+3*i;
  checks[c]=checks[c].replace(`s.v[F_LAYER_ATTACHMENTS]==${i}`,`s.v[F_LAYER_ATTACHMENTS]==2&&s.v[F_LAYER_TARGET_CHECKS]==${i+2}`).replace("!glIsFramebuffer(fb[0])","glIsFramebuffer(fb[0])")+"&&glIsFramebuffer(fb[4])";
  checks[d]=checks[d].replace(`s.v[F_LAYER_ATTACHMENTS]==${i+1}`,"s.v[F_LAYER_ATTACHMENTS]==2").replace(`s.v[F_LAYER_TARGET_CHECKS]==${2*(i+1)}`,`s.v[F_LAYER_TARGET_CHECKS]==${i+3}`);
  if(i===1)checks[d]=checks[d].replaceAll("==fb[0]","==fb[4]");
 }
 checks[61]=checks[61].replace("F_LAYER_ATTACHMENTS]==3","F_LAYER_ATTACHMENTS]==2").replace("F_LAYER_TARGET_CHECKS]==6","F_LAYER_TARGET_CHECKS]==5")+"&&glIsFramebuffer(fb[4])";
 checks[66]=checks[66].replace("!glIsFramebuffer(fb[3])","!glIsFramebuffer(fb[3])&&!glIsFramebuffer(fb[4])");
 checks.splice(51,0,"s.v[F_LAYER_ATTACHMENTS]==2&&s.v[F_LAYER_TARGET_CHECKS]==2&&fb[0]!=fb[4]&&glIsFramebuffer(fb[0])&&glIsFramebuffer(fb[4])&&(GLuint)get_int(GL_DRAW_FRAMEBUFFER_BINDING)==fb[4]&&attach_value(GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LAYER)==1");
 checks.splice(63,0,"attach_value(GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LAYER)==0&&s.v[F_LAYER_ATTACHMENTS]==2","attach_value(GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LAYER)==1&&s.v[F_LAYER_ATTACHMENTS]==2");
 Object.assign(map,{description:"Batch93 same translated ARM64 context; two preattached independent array-layer FBOs and independent accumulating partial copy destinations",checks:checks.map((expression,i)=>({id:i+1,expression})),fixedArrayFboSequence:[0,4,0],preattachedLayerFbos:[[0,0],[4,1]],arrayLayerAttachmentCount:2,arrayLayerTargetChecks:5,framebufferNamesGenerated:5,retiredGlNames:13});
 equal(sites,map,"fixed attachment source map reconstructed from Batch92");
 const reads=Array.from({length:23},(_,i)=>v["read"+i+"Matches"]),shaderIndices=[3,4,5,6,7,11,12,13,14,15,19,20,21,22],arrayIndices=[0,1,2,8,9,10,16,17,18];
 assert(Object.keys(v).length===391&&checks.length===77&&v.contextCreated===1&&v.contextDestroyed===1,"exact field and checkpoint scope");
 return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,checkpointCount:50,events:46,readbacks:23,expectedBytesMatched:reads.reduce((s,x)=>s+x,0),totalByteComparisons:5888,shaderBytesMatched:shaderIndices.reduce((s,i)=>s+reads[i],0),shaderByteComparisons:3584,arrayBytesMatched:arrayIndices.reduce((s,i)=>s+reads[i],0),arrayByteComparisons:2304,fixedArrayFboSequence:[0,4,0],preattachedLayerFbos:[[0,0],[4,1]],layerAttachments:2,layerTargetChecks:5,retiredGlNames:13,middleDirectReadExpected:v.read8Matches,middleDirectReadOtherLayer:v.read8Palette0Matches,middleArrayRegionExpected:v.cycle1ArrayRegionExpectedMatches,middleArrayRegionOtherLayer:v.cycle1ArrayRegionOtherLayerMatches,returnArrayOutsideExpectedMatches:v.cycle2ArrayOutsideExpectedMatches,...a.batch93StageExact,batch93FixedLayerFbosVerified:true,batch93ExactTextureLayersVerified:false,batch92ExactAcceptanceRemainsFalse:true,rootCauseEstablished:false,translationCausationEstablished:false,nativeArm64RuntimeVerified:false,physicalGpuVerified:false,gameTextureLayerPathTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppTextureLayersFixedFboPartialCopyControlArchiveNegatives(r,prior,priorSites,sites){
 const clone=x=>JSON.parse(JSON.stringify(x));let rejected=0;
 function reject(a,b){let failed=false;try{verifyArmAppTextureLayersFixedFboPartialCopyControlArchive(a,prior,priorSites,b)}catch(e){failed=true;}if(!failed)throw Error("Batch93 archive mutation accepted");rejected++;}
 function walk(x,path,kind){
  if(x!==null&&typeof x==="object"){for(const key of Object.keys(x))walk(x[key],[...path,key],kind);return;}
  const a=kind===0?clone(r):r,b=kind===1?clone(sites):sites,root=kind===0?a:b,p=path.slice(0,-1).reduce((v,key)=>v[key],root),key=path[path.length-1];
  p[key]=typeof x==="boolean"?!x:typeof x==="number"?x+1:x===null?1:x+"-mutated";reject(a,b);
 }
 walk(r,[],0);walk(sites,[],1);
 for(const mutate of [
  a=>{a.batch93DirectReadsExact=true;a.batch93ArrayCopiesExact=true;a.batch93CombinedReadCopyExact=true;a.batch93ExactTextureLayersVerified=true;},
  a=>{a.nativeLayerAttachmentSwitchingVerified=true;a.application.native.layerAttachments=3;a.application.native.layerTargetChecks=6;},
  a=>{a.nativeArm64Verified=true;a.translationCausationEstablished=true;},
  a=>{a.application.native.cycle1ArrayRegionExpectedMatches=24;a.application.native.cycle1ArrayRegionOtherLayerMatches=6;},
  a=>{a.application.native.cycle2ArrayOutsideExpectedMatches=232;a.application.native.read18Matches=256;},
  a=>{a.application.native.cycle1ShaderOutsideChangedBytes=1;},
  a=>{a.application.native.rawPixels=[255,0,255,255];}
 ]){const x=clone(r);mutate(x.aggregate);reject(x,sites);}
 for(const mutate of [s=>s.fixedArrayFboSequence=[0,0,0],s=>s.preattachedLayerFbos.reverse(),s=>s.checks.splice(51,1),s=>s.checks[59].expression=s.checks[59].expression.replace("F_LAYER_ATTACHMENTS]==2","F_LAYER_ATTACHMENTS]==3")]){const x=clone(sites);mutate(x);reject(r,x);}
 return rejected;
}

const armAppTextureLayersFixedFboPartialCopyControlRecord=JSON.parse(readFileSync(new URL("./evidence/47695617975.json",import.meta.url),"utf8"));
const armAppTextureLayersFixedFboPartialCopyControlSites=JSON.parse(readFileSync(new URL("./evidence/batch93-diagnostic-sites.json",import.meta.url),"utf8"));
const armAppTextureLayersFixedFboPartialCopyControlArchive=verifyArmAppTextureLayersFixedFboPartialCopyControlArchive(armAppTextureLayersFixedFboPartialCopyControlRecord,armAppTextureLayersDualPartialCopyControlRecord,armAppTextureLayersDualPartialCopyControlSites,armAppTextureLayersFixedFboPartialCopyControlSites);
const armAppTextureLayersFixedFboPartialCopyControlNegatives=checkArmAppTextureLayersFixedFboPartialCopyControlArchiveNegatives(armAppTextureLayersFixedFboPartialCopyControlRecord,armAppTextureLayersDualPartialCopyControlRecord,armAppTextureLayersDualPartialCopyControlSites,armAppTextureLayersFixedFboPartialCopyControlSites);

function verifyArmAppTextureLayersExplicitLodArchive(r,prior,baseSites,sites){
 const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP EXPLICIT ARRAY LOD: "+msg)};
 const clone=x=>JSON.parse(JSON.stringify(x)),canon=x=>x===null||typeof x!=="object"?x:Array.isArray(x)?x.map(canon):Object.fromEntries(Object.keys(x).sort().map(k=>[k,canon(x[k])]));
 const equal=(a,b,msg)=>assert(JSON.stringify(canon(a))===JSON.stringify(canon(b)),msg);
 assert(prior.run===47695617975&&prior.aggregate.batch93FixedLayerFbosVerified===true&&prior.aggregate.batch93CombinedReadCopyExact===false&&prior.aggregate.batch93ExactTextureLayersVerified===false,"Batch93 archived independently; not promoted");
 const expected=clone(prior),a=expected.aggregate,run=47697842174,sourceRevision="b32c17c58f0e42824fe09ce2c121072c8f3129b4";
 Object.assign(expected,{run,job:146234829603,sourceRevision});
 for(const key of Object.keys(a))if(/^batch(7[6-9]|8[0-9]|9[0-3])/.test(key)||["diagnosticCompleted","allOperationGuardsCompleted","comparableGuestConfigurationVerified","translatedArm64FixedFboPartialCopyControlCompleted","translationCausationEstablished","comparableGuestConfiguration"].includes(key))delete a[key];
 Object.assign(a,{run:String(run),sourceRevision,evidenceKind:"owned_single_x86_64_app_translated_arm64_texture_layers_explicit_lod",translationAdvertisementVerified:true,translatedArm64ExplicitArrayLodVerified:true,explicitArrayLodSamplingVerified:true,batch93ExactAcceptanceRemainsFalse:true,translationAdmission:{arm64AbiAdvertised:true,bridgeMatchesExpected:true},outcome:"arm64_app_native_explicit_array_lod_sampling_via_translation_verified"});
 a.publicSdkInventory.availableGiBAtStart=87;
 Object.assign(a.packageIdentity,{librarySha256:"011ff593b319ecc90bb0148cbc380ffd9188679f820cf39e383f29f93c36af30",apkSha256:"01f575d4021c70c6c9cebe8081e753b7f6016cd58d931e3c9d20807e6ea235f3"});
 Object.assign(a.instrumentationStatus,{checkpointCount:30,lastCheckpoint:29,lastNativePhase:26});
 const sequence=[[0,0],[1,1],[1,0],[0,1],[0,0]];
 // Independent reconstruction of each actual mip level's coordinate-coded RGBA texels;
 // expand the 4x4 level to 8x8 with explicit integer texel coordinates, not filtering.
 const texels=Array.from({length:4},(_,epoch)=>{const level=epoch>>1,size=8>>level;return Array.from({length:size*size},(_,i)=>[16+40*epoch+i%size,32+40*epoch+Math.floor(i/size),48+40*epoch+i,255]);});
 const pixels=sequence.map(([layer,level])=>{const size=8>>level,src=texels[2*level+layer];return Array.from({length:64},(_,i)=>src[(Math.floor(i/8)>>level)*size+((i%8)>>level)]).flat()});
 const hashes=pixels.map(p=>p.reduce((h,b)=>Math.imul(h^b,16777619)>>>0,2166136261));
 assert(new Set(hashes.slice(0,4)).size===4&&hashes[0]===hashes[4]&&pixels[0].every((b,i)=>b===pixels[4][i]),"four distinct level/layer patterns and return");
 const uploadedBytes=texels.reduce((n,p)=>n+4*p.length,0);
 const native={machine:183,pointerBytes:8,uidMatches:1,pidMatches:1,tidMatches:1,displayInitialized:1,apiBound:1,rgbaPbufferConfigVerified:1,pbufferCreated:1,pbufferDimensionsVerified:1,contextCreated:1,clientVersionAdmitted:1,currentBindingVerified:1,glMajorAdmitted:1,arrayLimitsAdmitted:1,arrayTexturesCreated:1,allocatedLayers:2,allocatedLevels:2,arrayImmutableStorageVerified:1,arraySamplingStateVerified:1,layerUploads:4,uploadedBytes,framebufferNamesGenerated:1,targetTexturesCreated:1,targetAttachmentChecks:11,compiledShaders:2,linkedProgram:1,samplerUniformsLocated:3,vertexArrayCreated:1,samplerBindingsVerified:5,samplerDraws:5,samplerTargetClears:5,samplerReadbacks:5};
 pixels.forEach((p,i)=>{native["read"+i+"Matches"]=p.length;native["read"+i+"Hash"]=hashes[i];});
 Object.assign(native,{returnBytesIdentical:256,totalByteComparisons:pixels.reduce((n,p)=>n+p.length,0),bindingsCleared:1,glObjectsDeleted:7,glErrorsAbsent:1,bindingReleased:1,contextDestroyed:1,surfaceDestroyed:1,displayTerminated:1,callerRetained:1,eventCount:26});
 a.application={outcome:"pass",identityVerified:true,libraryLoaded:true,javaCallerRetained:true,native,trace:Array.from({length:26},(_,i)=>i+1),lastCompletedPhase:26,nativeDiagnostic:null};
 expected.oracleSelfTest={oracleSelfTestPassed:true,negativeControlsRejected:193,arm64MachineAndCallerTidRequired:true,x86GuestAndBridgeAdvertisementRequired:true,arm64PackageSelectionRequired:true,pbufferAndCurrentContextRequired:true,arrayStorageAndUploadAdmissionRequired:true,explicitLevelAndLayerSequenceRequired:true,independentExactLevelLayerSamplerOracleVerified:true,noArrayFboOrGeneratedMipmapsRequired:true,textureLayerFramebufferProgramAndContextRetirementRequired:true,enumNamespaceCollisionRejected:true,boundedCheckpointClassifierVerified:true,failedAssertionDiagnosticVerified:true,partialNotPromoted:true};
 equal(r,expected,"full aggregate, admission, independent hashes, counters, acceptance boundaries");
 const expressions=baseSites.checks.map(c=>c.expression.replace(/\s+/g,""));
 const changes={15:expressions[14].replace("selected==layer&&unit==0","selected==layer&&selectedLod==lod&&epoch==2*lod+layer&&unit==0"),32:expressions[31].replace("&&fb[1]!=0&&fb[0]!=fb[1]",""),33:expressions[32]+"&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_IMMUTABLE_LEVELS)==2",34:expressions[33].replace("GL_TEXTURE_MIN_FILTER)==GL_NEAREST","GL_TEXTURE_MIN_FILTER)==GL_NEAREST_MIPMAP_NEAREST").replace("GL_TEXTURE_MAX_LEVEL)==0","GL_TEXTURE_MAX_LEVEL)==1"),40:"unitLocation>=0&&layerLocation>=0&&lodLocation>=0&&unitLocation!=layerLocation&&unitLocation!=lodLocation&&layerLocation!=lodLocation",43:"images[0][i]==images[4][i]",46:"s.v[F_TOTAL_BYTE_COMPARISONS]==1280&&s.v[F_LAYER_UPLOADS]==4&&s.v[F_UPLOADED_BYTES]==640&&s.v[F_SAMPLER_DRAWS]==5&&s.v[F_SAMPLER_READBACKS]==5&&eglGetCurrentContext()==ctx",48:expressions[47].replace("&&!glIsFramebuffer(fb[1])","")};
 const checks=expressions.flatMap((e,i)=>[9,36,44,45].includes(i+1)?[]:[changes[i+1]??e]).map((expression,i)=>({id:i+1,expression}));
 equal(sites,{schema:1,description:"Batch94 explicit array texelFetch level/layer; no source FBO attachment or generated mipmaps",checks,nativeCheckpointOffset:3,expectedTraceLength:26,side:8,layers:2,levels:2,sequence,uploadedBytes,hashes},"reconstructed normalized source map");
 assert(checks.length===51&&Object.keys(native).length===54,"exact source and report schema");
 return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,levels:[8,4],layers:2,sequence,uploadedBytes,readbacks:5,totalByteComparisons:1280,expectedBytesMatched:1280,hashes,returnBytesIdentical:256,events:26,checkpointCount:30,explicitArrayLodSamplingVerified:true,nativeArm64RuntimeVerified:false,generatedMipmapsVerified:false,arrayFilteringVerified:false,directArrayFboRepairVerified:false,gameTextureLayerPathTested:false,sharedGameplayVerified:false,batch93ExactAcceptanceRemainsFalse:true,freshExecution:false};
}

function checkArmAppTextureLayersExplicitLodArchiveNegatives(r,prior,baseSites,sites){
 const clone=x=>JSON.parse(JSON.stringify(x));let rejected=0;
 function reject(a,b){let failed=false;try{verifyArmAppTextureLayersExplicitLodArchive(a,prior,baseSites,b)}catch(e){failed=true;}if(!failed)throw Error("Batch94 archive mutation accepted");rejected++;}
 function walk(x,path,kind){
  if(x!==null&&typeof x==="object"){for(const k of Object.keys(x))walk(x[k],[...path,k],kind);return;}
  const a=kind===0?clone(r):r,b=kind===1?clone(sites):sites,root=kind===0?a:b,parent=path.slice(0,-1).reduce((v,k)=>v[k],root),key=path[path.length-1];
  parent[key]=typeof x==="boolean"?!x:typeof x==="number"?x+1:x===null?1:x+"-mutated";reject(a,b);
 }
 walk(r,[],0);walk(sites,[],1);
 for(const mutate of [a=>{a.nativeArm64Verified=true;a.nativeArmGuestBootVerified=true;},a=>{a.arrayMipmappingVerified=true;a.arrayFilteringVerified=true;},a=>{a.batch93ExactAcceptanceRemainsFalse=false;a.nativeLayerAttachmentSwitchingVerified=true;},a=>{a.application.native.read1Hash=a.application.native.read2Hash;a.application.native.read1Matches=256;},a=>{a.application.native.allocatedLevels=1;a.application.native.layerUploads=2;},a=>{a.application.native.rawPixelBytes=[255];},a=>{a.application.native.read4Hash=a.application.native.read3Hash;a.application.native.returnBytesIdentical=256;}]){const x=clone(r);mutate(x.aggregate);reject(x,sites);}
 for(const mutate of [s=>s.sequence[1]=[1,0],s=>s.checks[13].expression="true",s=>s.checks[31].expression=s.checks[31].expression.replace("IMMUTABLE_LEVELS)==2","IMMUTABLE_LEVELS)==1"),s=>s.hashes.reverse(),s=>s.checks.pop()]){const x=clone(sites);mutate(x);reject(r,x);}
 return rejected;
}

const armAppTextureLayersExplicitLodRecord=JSON.parse(readFileSync(new URL("./evidence/47697842174.json",import.meta.url),"utf8"));
const armAppTextureLayersExplicitLodSites=JSON.parse(readFileSync(new URL("./evidence/batch94-diagnostic-sites.json",import.meta.url),"utf8"));
const armAppTextureLayersExplicitLodArchive=verifyArmAppTextureLayersExplicitLodArchive(armAppTextureLayersExplicitLodRecord,armAppTextureLayersFixedFboPartialCopyControlRecord,armAppTextureLayersSites,armAppTextureLayersExplicitLodSites);
const armAppTextureLayersExplicitLodNegatives=checkArmAppTextureLayersExplicitLodArchiveNegatives(armAppTextureLayersExplicitLodRecord,armAppTextureLayersFixedFboPartialCopyControlRecord,armAppTextureLayersSites,armAppTextureLayersExplicitLodSites);

function verifyArmAppTextureLayersGeneratedLodArchive(r,prior,priorSites,sites){
 const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP GENERATED ARRAY LOD: "+msg)};
 const clone=x=>JSON.parse(JSON.stringify(x)),canon=x=>x===null||typeof x!=="object"?x:Array.isArray(x)?x.map(canon):Object.fromEntries(Object.keys(x).sort().map(k=>[k,canon(x[k])]));
 const equal=(a,b,msg)=>assert(JSON.stringify(canon(a))===JSON.stringify(canon(b)),msg);
 assert(prior.run===47697842174&&prior.aggregate.explicitArrayLodSamplingVerified===true&&prior.aggregate.arrayMipmappingVerified===false&&prior.aggregate.batch93ExactAcceptanceRemainsFalse===true,"independent Batch94 level selection and unchanged direct-path failure");
 const expected=clone(prior),a=expected.aggregate,run=47699862326,sourceRevision="241c3a0b0d058469e58bde8575409133fd0cc670";
 Object.assign(expected,{run,job:146241205617,sourceRevision});
 delete a.translatedArm64ExplicitArrayLodVerified;delete a.explicitArrayLodSamplingVerified;
 Object.assign(a,{run:String(run),sourceRevision,evidenceKind:"owned_single_x86_64_app_translated_arm64_texture_layers_generated_lod",translatedArm64GeneratedArrayLodVerified:true,generatedArrayLodSamplingVerified:true,batch94ExplicitLodAcceptanceUnchanged:true,outcome:"arm64_app_native_generated_array_lod_sampling_via_translation_verified"});
 a.publicSdkInventory.availableGiBAtStart=83;
 Object.assign(a.packageIdentity,{librarySha256:"66269796b9f48c194d74c5952d4cf3b1342e5b9a3ff0e1e48e8262899840c84d",apkSha256:"f6df6532a09f210e64f90b84822e8055b0a9ad834764883123d9fd59d1b6373f"});
 // Compute base images, reduce each 2x2 block independently, then
 // expand the generated level via the explicit integer observation coordinates.
 const bases=Array.from({length:2},(_,layer)=>Array.from({length:64},(_,i)=>{const x=Math.floor((i%8)/2),y=Math.floor(Math.floor(i/8)/2);return [16+112*layer+x,32+112*layer+y,48+128*layer+4*y+x,255]}));
 const mips=bases.map(base=>Array.from({length:16},(_,i)=>{const j=2*(i%4)+16*Math.floor(i/4),block=[base[j],base[j+1],base[j+8],base[j+9]];assert(block.every(q=>q.every((v,c)=>v===block[0][c])),"constant aligned blocks");return block[0].map((_,c)=>block.reduce((s,q)=>s+q[c],0)/4)}));
 const sequence=[[0,0],[1,1],[1,0],[0,1],[0,0]];
 const pixels=sequence.map(([layer,level])=>Array.from({length:64},(_,i)=>level===0?bases[layer][i]:mips[layer][4*Math.floor(Math.floor(i/8)/2)+Math.floor((i%8)/2)]).flat());
 const hashes=pixels.map(p=>p.reduce((h,b)=>Math.imul(h^b,16777619)>>>0,2166136261));
 const count=(a,b)=>a.reduce((n,v,i)=>n+(v===b[i]?1:0),0);
 const generatedToBaseBytesIdentical=count(pixels[0],pixels[3])+count(pixels[1],pixels[2]),returnBytesIdentical=count(pixels[0],pixels[4]),uploadedBytes=bases.reduce((n,p)=>n+p.length*4,0),totalByteComparisons=pixels.reduce((n,p)=>n+p.length,0);
 assert(new Set(hashes).size===2&&hashes[0]!==hashes[1]&&generatedToBaseBytesIdentical===512&&returnBytesIdentical===256,"layer isolation and constant-block reduction");
 const native=a.application.native;
 Object.assign(native,{layerUploads:2,uploadedBytes,mipmapGenerationCalls:1,generatedToBaseBytesIdentical,returnBytesIdentical,totalByteComparisons});
 pixels.forEach((p,i)=>{native["read"+i+"Matches"]=p.length;native["read"+i+"Hash"]=hashes[i];});
 expected.oracleSelfTest.negativeControlsRejected=201;
 delete expected.oracleSelfTest.noArrayFboOrGeneratedMipmapsRequired;
 Object.assign(expected.oracleSelfTest,{baseOnlyUploadAndOneMipmapGenerationRequired:true,noArrayFboRequired:true});
 equal(r,expected,"complete aggregate and independent base/reduced image oracle");
 const checks=priorSites.checks.flatMap(c=>c.id===34?[c.expression,"s.v[F_LAYER_UPLOADS]==2&&s.v[F_UPLOADED_BYTES]==512&&s.v[F_MIPMAP_GENERATION_CALLS]==0&&get_int(GL_ACTIVE_TEXTURE)==GL_TEXTURE0&&(GLuint)get_int(GL_TEXTURE_BINDING_2D_ARRAY)==source&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_BASE_LEVEL)==0&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAX_LEVEL)==1&&!glIsFramebuffer(fb[0])","s.v[F_MIPMAP_GENERATION_CALLS]==1&&(GLuint)get_int(GL_TEXTURE_BINDING_2D_ARRAY)==source&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_IMMUTABLE_LEVELS)==2"]:c.id===42?["images[0][i]==images[3][i]&&images[1][i]==images[2][i]","s.v[F_TOTAL_BYTE_COMPARISONS]==1280&&s.v[F_LAYER_UPLOADS]==2&&s.v[F_UPLOADED_BYTES]==512&&s.v[F_MIPMAP_GENERATION_CALLS]==1&&s.v[F_GENERATED_TO_BASE_BYTES_IDENTICAL]==512&&s.v[F_SAMPLER_DRAWS]==5&&s.v[F_SAMPLER_READBACKS]==5&&eglGetCurrentContext()==ctx"]:[c.expression]).map((expression,i)=>({id:i+1,expression}));
 equal(sites,{schema:1,description:"Batch95 base-only uploads and one array glGenerateMipmap; explicit level/layer sampling; no array source FBO",checks,nativeCheckpointOffset:3,expectedTraceLength:26,side:8,layers:2,levels:2,sequence,uploadedBytes,mipmapGenerationCalls:1,generatedToBaseBytesIdentical,hashes},"independently derived source map");
 assert(checks.length===54&&Object.keys(native).length===56,"exact report and source schema");
 return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,levels:[8,4],layers:2,sequence,uploadedBytes,layerUploads:2,mipmapGenerationCalls:1,readbacks:5,totalByteComparisons,expectedBytesMatched:totalByteComparisons,hashes,generatedToBaseBytesIdentical,returnBytesIdentical,events:26,checkpointCount:30,generatedArrayLodSamplingVerified:true,arbitraryMipmapReductionVerified:false,arrayFilteringVerified:false,nativeArm64RuntimeVerified:false,directArrayFboRepairVerified:false,gameTextureLayerPathTested:false,sharedGameplayVerified:false,batch93ExactAcceptanceRemainsFalse:true,batch94ExplicitLodAcceptanceUnchanged:true,freshExecution:false};
}

function checkArmAppTextureLayersGeneratedLodArchiveNegatives(r,prior,priorSites,sites){
 const clone=x=>JSON.parse(JSON.stringify(x));let rejected=0;
 function reject(a,b){let failed=false;try{verifyArmAppTextureLayersGeneratedLodArchive(a,prior,priorSites,b)}catch(e){failed=true;}if(!failed)throw Error("Batch95 archive mutation accepted");rejected++;}
 function walk(x,path,kind){
  if(x!==null&&typeof x==="object"){for(const k of Object.keys(x))walk(x[k],[...path,k],kind);return;}
  const a=kind===0?clone(r):r,b=kind===1?clone(sites):sites,root=kind===0?a:b,parent=path.slice(0,-1).reduce((v,k)=>v[k],root),key=path[path.length-1];
  parent[key]=typeof x==="boolean"?!x:typeof x==="number"?x+1:x===null?1:x+"-mutated";reject(a,b);
 }
 walk(r,[],0);walk(sites,[],1);
 for(const mutate of [a=>{a.nativeArm64Verified=true;a.nativeArmGuestBootVerified=true;},a=>{a.arrayMipmappingVerified=true;a.arrayFilteringVerified=true;},a=>{a.batch93ExactAcceptanceRemainsFalse=false;a.nativeLayerAttachmentSwitchingVerified=true;},a=>{a.application.native.mipmapGenerationCalls=0;a.application.native.layerUploads=4;a.application.native.uploadedBytes=640;},a=>{a.application.native.read1Hash=a.application.native.read0Hash;a.application.native.generatedToBaseBytesIdentical=512;},a=>{a.application.native.generatedToBaseBytesIdentical=0;},a=>{a.application.native.rawPixelBytes=[255];},a=>{a.application.native.read4Hash=a.application.native.read1Hash;a.application.native.returnBytesIdentical=256;}]){const x=clone(r);mutate(x.aggregate);reject(x,sites);}
 for(const mutate of [s=>s.sequence[1]=[1,0],s=>s.checks[34].expression="true",s=>s.checks[35].expression=s.checks[35].expression.replace("CALLS]==1","CALLS]==0"),s=>s.hashes.reverse(),s=>s.checks.pop()]){const x=clone(sites);mutate(x);reject(r,x);}
 return rejected;
}

const armAppTextureLayersGeneratedLodRecord=JSON.parse(readFileSync(new URL("./evidence/47699862326.json",import.meta.url),"utf8"));
const armAppTextureLayersGeneratedLodSites=JSON.parse(readFileSync(new URL("./evidence/batch95-diagnostic-sites.json",import.meta.url),"utf8"));
const armAppTextureLayersGeneratedLodArchive=verifyArmAppTextureLayersGeneratedLodArchive(armAppTextureLayersGeneratedLodRecord,armAppTextureLayersExplicitLodRecord,armAppTextureLayersExplicitLodSites,armAppTextureLayersGeneratedLodSites);
const armAppTextureLayersGeneratedLodNegatives=checkArmAppTextureLayersGeneratedLodArchiveNegatives(armAppTextureLayersGeneratedLodRecord,armAppTextureLayersExplicitLodRecord,armAppTextureLayersExplicitLodSites,armAppTextureLayersGeneratedLodSites);

function verifyArmAppTextureLayersLinearFilterArchive(r,prior,priorSites,sites){
 const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP LINEAR ARRAY FILTER: "+msg)};
 const clone=x=>JSON.parse(JSON.stringify(x)),canon=x=>x===null||typeof x!=="object"?x:Array.isArray(x)?x.map(canon):Object.fromEntries(Object.keys(x).sort().map(k=>[k,canon(x[k])]));
 const equal=(a,b,msg)=>assert(JSON.stringify(canon(a))===JSON.stringify(canon(b)),msg);
 assert(prior.run===47697842174&&prior.aggregate.explicitArrayLodSamplingVerified===true&&prior.aggregate.arrayFilteringVerified===false&&prior.aggregate.batch93ExactAcceptanceRemainsFalse===true,"independent Batch94 level selection and unchanged direct-path failure");
 const expected=clone(prior),a=expected.aggregate,run=47701957008,sourceRevision="1229f191afda8ec87927817872ee71a13f278fbc";
 Object.assign(expected,{run,job:146247779743,sourceRevision});
 delete a.translatedArm64ExplicitArrayLodVerified;delete a.explicitArrayLodSamplingVerified;
 Object.assign(a,{run:String(run),sourceRevision,evidenceKind:"owned_single_x86_64_app_translated_arm64_texture_layers_linear_filter",translatedArm64LinearArraySamplingVerified:true,baseLevelLinearArraySamplingVerified:true,batch94ExplicitLodAcceptanceUnchanged:true,batch95GeneratedLodAcceptanceUnchanged:true,outcome:"arm64_app_native_base_level_linear_array_sampling_via_translation_verified"});
 Object.assign(a.packageIdentity,{librarySha256:"9ad9f266c20b6c98768c8521629151835ad221d0db9beb4f2a8c55fc80e1e5a9",apkSha256:"c5b04a6f044b515cbe22f721cfb16848cb2c3bd8356b5f6c842c4931294a78f7"});
 // Independent spatial sampler: normalized center or half-texel offset,
 // clamp each neighbor before applying separable bilinear weights.
 const base=Array.from({length:2},(_,l)=>Array.from({length:64},(_,i)=>{const x=i%8,y=Math.floor(i/8);return [16+112*l+4*x,32+112*l+4*y,48+128*l+4*x+4*y,255]}));
 const clamp=i=>Math.max(0,Math.min(7,i));
 function sample(l,offset,x,y){
  const sx=x+offset/2,sy=y+offset/2,x0=Math.floor(sx),y0=Math.floor(sy),tx=sx-x0,ty=sy-y0;
  const q=(u,v)=>base[l][8*clamp(v)+clamp(u)];
  return Array.from({length:4},(_,c)=>(1-ty)*((1-tx)*q(x0,y0)[c]+tx*q(x0+1,y0)[c])+ty*((1-tx)*q(x0,y0+1)[c]+tx*q(x0+1,y0+1)[c]));
 }
 const layerOffsetSequence=[[0,0],[1,1],[1,0],[0,1],[0,0]],pixels=layerOffsetSequence.map(([l,o])=>Array.from({length:64},(_,i)=>sample(l,o,i%8,Math.floor(i/8))).flat());
 assert(pixels.every(p=>p.every(v=>Number.isInteger(v)&&v>=0&&v<=255)),"integer-byte bilinear oracle");
 const hashes=pixels.map(p=>p.reduce((h,b)=>Math.imul(h^b,16777619)>>>0,2166136261));
 const changed=(p,q)=>p.reduce((n,v,i)=>n+(v!==q[i]?1:0),0);
 const interpolationChangedBytes=changed(pixels[0],pixels[3])+changed(pixels[2],pixels[1]),interpolationUnchangedBytes=512-interpolationChangedBytes,returnBytesIdentical=256-changed(pixels[0],pixels[4]),uploadedBytes=base.reduce((n,p)=>n+p.length*4,0),totalByteComparisons=pixels.reduce((n,p)=>n+p.length,0);
 assert(new Set(hashes).size===4&&interpolationChangedBytes===350&&interpolationUnchangedBytes===162&&returnBytesIdentical===256,"distinct layers, clamped bilinear change and return");
 const native=a.application.native;
 Object.assign(native,{allocatedLevels:1,layerUploads:2,uploadedBytes,interpolationChangedBytes,interpolationUnchangedBytes,returnBytesIdentical,totalByteComparisons});
 pixels.forEach((p,i)=>{native["read"+i+"Matches"]=p.length;native["read"+i+"Hash"]=hashes[i];});
 expected.oracleSelfTest.negativeControlsRejected=202;
 delete expected.oracleSelfTest.explicitLevelAndLayerSequenceRequired;delete expected.oracleSelfTest.independentExactLevelLayerSamplerOracleVerified;
 Object.assign(expected.oracleSelfTest,{layerAndCoordinateModeSequenceRequired:true,independentBilinearSamplerOracleVerified:true,linearClampStateRequired:true});
 equal(r,expected,"complete aggregate and independent bilinear pixel oracle");
 const filterState="tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER)==GL_LINEAR&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER)==GL_LINEAR&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_S)==GL_CLAMP_TO_EDGE&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_T)==GL_CLAMP_TO_EDGE&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_BASE_LEVEL)==0&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAX_LEVEL)==0";
 const checks=priorSites.checks.flatMap(c=>c.id===14?[c.expression.replace("selectedLod==lod&&epoch==2*lod+layer","selectedOffset==offset&&epoch==2*offset+layer")+"&&"+filterState]:c.id===32?[c.expression.replace("GL_TEXTURE_IMMUTABLE_LEVELS)==2","GL_TEXTURE_IMMUTABLE_LEVELS)==1")]:c.id===33?[filterState]:c.id===38?[c.expression.replaceAll("lodLocation","offsetLocation")]:c.id===42?["a==shouldChange&&b==shouldChange","s.v[F_TOTAL_BYTE_COMPARISONS]==1280&&s.v[F_LAYER_UPLOADS]==2&&s.v[F_UPLOADED_BYTES]==512&&s.v[F_INTERPOLATION_CHANGED_BYTES]==350&&s.v[F_INTERPOLATION_UNCHANGED_BYTES]==162&&s.v[F_SAMPLER_DRAWS]==5&&s.v[F_SAMPLER_READBACKS]==5&&eglGetCurrentContext()==ctx"]:[c.expression]).map((expression,i)=>({id:i+1,expression}));
 equal(sites,{schema:1,description:"Batch96 base-level GL_LINEAR center and midpoint array sampling; clamp edges; no array source FBO",checks,nativeCheckpointOffset:3,expectedTraceLength:26,side:8,layers:2,levels:1,layerOffsetSequence,uploadedBytes,interpolationChangedBytes,interpolationUnchangedBytes,hashes},"independently derived source map");
 assert(checks.length===52&&Object.keys(native).length===56,"exact report and source schema");
 return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,levels:[8],layers:2,layerOffsetSequence,uploadedBytes,readbacks:5,totalByteComparisons,expectedBytesMatched:totalByteComparisons,hashes,interpolationChangedBytes,interpolationUnchangedBytes,returnBytesIdentical,events:26,checkpointCount:30,baseLevelLinearArraySamplingVerified:true,generalArrayFilteringVerified:false,mipLevelInterpolationVerified:false,nativeArm64RuntimeVerified:false,directArrayFboRepairVerified:false,gameTextureLayerPathTested:false,sharedGameplayVerified:false,batch93ExactAcceptanceRemainsFalse:true,batch94ExplicitLodAcceptanceUnchanged:true,batch95GeneratedLodAcceptanceUnchanged:true,freshExecution:false};
}

function checkArmAppTextureLayersLinearFilterArchiveNegatives(r,prior,priorSites,sites){
 const clone=x=>JSON.parse(JSON.stringify(x));let rejected=0;
 function reject(a,b){let failed=false;try{verifyArmAppTextureLayersLinearFilterArchive(a,prior,priorSites,b)}catch(e){failed=true;}if(!failed)throw Error("Batch96 archive mutation accepted");rejected++;}
 function walk(x,path,kind){
  if(x!==null&&typeof x==="object"){for(const k of Object.keys(x))walk(x[k],[...path,k],kind);return;}
  const a=kind===0?clone(r):r,b=kind===1?clone(sites):sites,root=kind===0?a:b,parent=path.slice(0,-1).reduce((v,k)=>v[k],root),key=path[path.length-1];
  parent[key]=typeof x==="boolean"?!x:typeof x==="number"?x+1:x===null?1:x+"-mutated";reject(a,b);
 }
 walk(r,[],0);walk(sites,[],1);
 for(const mutate of [a=>{a.nativeArm64Verified=true;a.nativeArmGuestBootVerified=true;},a=>{a.arrayMipmappingVerified=true;a.arrayFilteringVerified=true;},a=>{a.batch93ExactAcceptanceRemainsFalse=false;a.nativeLayerAttachmentSwitchingVerified=true;},a=>{a.application.native.read1Hash=a.application.native.read2Hash;a.application.native.interpolationChangedBytes=0;a.application.native.interpolationUnchangedBytes=512;},a=>{a.application.native.interpolationChangedBytes=351;a.application.native.interpolationUnchangedBytes=161;},a=>{a.application.native.rawPixelBytes=[255];},a=>{a.application.native.read4Hash=a.application.native.read1Hash;a.application.native.returnBytesIdentical=256;}]){const x=clone(r);mutate(x.aggregate);reject(x,sites);}
 for(const mutate of [s=>s.layerOffsetSequence[1]=[1,0],s=>s.checks[13].expression=s.checks[13].expression.replace("GL_LINEAR","GL_NEAREST"),s=>s.checks[32].expression=s.checks[32].expression.replace("GL_CLAMP_TO_EDGE","GL_REPEAT"),s=>s.hashes.reverse(),s=>s.checks.pop()]){const x=clone(sites);mutate(x);reject(r,x);}
 return rejected;
}

const armAppTextureLayersLinearFilterRecord=JSON.parse(readFileSync(new URL("./evidence/47701957008.json",import.meta.url),"utf8"));
const armAppTextureLayersLinearFilterSites=JSON.parse(readFileSync(new URL("./evidence/batch96-diagnostic-sites.json",import.meta.url),"utf8"));
const armAppTextureLayersLinearFilterArchive=verifyArmAppTextureLayersLinearFilterArchive(armAppTextureLayersLinearFilterRecord,armAppTextureLayersExplicitLodRecord,armAppTextureLayersExplicitLodSites,armAppTextureLayersLinearFilterSites);
const armAppTextureLayersLinearFilterNegatives=checkArmAppTextureLayersLinearFilterArchiveNegatives(armAppTextureLayersLinearFilterRecord,armAppTextureLayersExplicitLodRecord,armAppTextureLayersExplicitLodSites,armAppTextureLayersLinearFilterSites);

function verifyArmAppTextureLayersTrilinearFilterArchive(r,prior,priorSites,sites){
 const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP TRILINEAR ARRAY FILTER: "+msg)};
 const clone=x=>JSON.parse(JSON.stringify(x)),canon=x=>x===null||typeof x!=="object"?x:Array.isArray(x)?x.map(canon):Object.fromEntries(Object.keys(x).sort().map(k=>[k,canon(x[k])]));
 const equal=(a,b,msg)=>assert(JSON.stringify(canon(a))===JSON.stringify(canon(b)),msg);
 assert(prior.run===47701957008&&prior.aggregate.baseLevelLinearArraySamplingVerified===true&&prior.aggregate.arrayFilteringVerified===false&&prior.aggregate.batch93ExactAcceptanceRemainsFalse===true,"independent Batch96 base-level filtering and unchanged direct-path failure");
 const expected=clone(prior),a=expected.aggregate,run=47704043270,sourceRevision="41409e6fc0d4a6180d176b39cc906ff2a0da84b9";
 Object.assign(expected,{run,job:146254378489,sourceRevision});
 delete a.translatedArm64LinearArraySamplingVerified;delete a.baseLevelLinearArraySamplingVerified;
 Object.assign(a,{run:String(run),sourceRevision,evidenceKind:"owned_single_x86_64_app_translated_arm64_texture_layers_trilinear_filter",translatedArm64TrilinearArraySamplingVerified:true,fractionalLodTrilinearArraySamplingVerified:true,batch96LinearAcceptanceUnchanged:true,outcome:"arm64_app_native_fractional_lod_trilinear_array_sampling_via_translation_verified"});
 Object.assign(a.packageIdentity,{librarySha256:"6e97cad15d5fbcb5591416e916e882a1c644db6e889d5373ca048fb901f8a905",apkSha256:"9facc4874e75bdb0d013cc2524773f4194694363ebf36f7f5e182fc61ff42bc3"});
 Object.assign(a.instrumentationStatus,{checkpointCount:32,lastCheckpoint:31,lastNativePhase:28});
 // Independently build each uploaded level and evaluate bilinear weights
 // at normalized output pixel centers, then interpolate between the two levels.
 const sizes=[8,4],textures=Array.from({length:2},(_,layer)=>sizes.map((n,level)=>Array.from({length:n*n},(_,i)=>{const x=i%n,y=Math.floor(i/n);return [16+96*layer+40*level+8*x,24+96*layer+40*level+8*y,32+96*layer+40*level+8*x+8*y,255]})));
 function bilinear(layer,level,x,y){
  const n=sizes[level],sx=(x+.5)*n/8-.5,sy=(y+.5)*n/8-.5,ix=Math.floor(sx),iy=Math.floor(sy),tx=sx-ix,ty=sy-iy,clamp=i=>Math.max(0,Math.min(n-1,i));
  const q=(u,v)=>textures[layer][level][n*clamp(v)+clamp(u)];
  return Array.from({length:4},(_,k)=>(1-tx)*(1-ty)*q(ix,iy)[k]+tx*(1-ty)*q(ix+1,iy)[k]+(1-tx)*ty*q(ix,iy+1)[k]+tx*ty*q(ix+1,iy+1)[k]);
 }
 const layerLodHalfSequence=[[0,0],[1,1],[0,2],[1,0],[0,1],[1,2],[0,0]];
 const pixels=layerLodHalfSequence.map(([layer,half])=>Array.from({length:64},(_,i)=>{const x=i%8,y=Math.floor(i/8),lo=bilinear(layer,0,x,y),hi=bilinear(layer,1,x,y),t=half/2;return lo.map((v,k)=>(1-t)*v+t*hi[k])}).flat());
 assert(pixels.every(p=>p.every(v=>Number.isInteger(v)&&v>=0&&v<=255)),"exact integer-byte trilinear oracle");
 const hashes=pixels.map(p=>p.reduce((h,b)=>Math.imul(h^b,16777619)>>>0,2166136261));
 const changed=(p,q)=>p.reduce((n,v,i)=>n+(v!==q[i]?1:0),0);
 const mipEndpointDifferentBytes=changed(pixels[0],pixels[2])+changed(pixels[3],pixels[5]),mipEndpointIdenticalBytes=512-mipEndpointDifferentBytes,midpointAverageBytesMatched=pixels[4].filter((v,i)=>2*v===pixels[0][i]+pixels[2][i]).length+pixels[1].filter((v,i)=>2*v===pixels[3][i]+pixels[5][i]).length,returnBytesIdentical=256-changed(pixels[0],pixels[6]),uploadedBytes=textures.flat().reduce((n,p)=>n+p.length*4,0),totalByteComparisons=pixels.reduce((n,p)=>n+p.length,0);
 assert(new Set(hashes).size===6&&mipEndpointDifferentBytes===376&&mipEndpointIdenticalBytes===136&&midpointAverageBytesMatched===512&&returnBytesIdentical===256,"distinct endpoint and layer samples, exact midpoint averages, return");
 const native=a.application.native;
 delete native.interpolationChangedBytes;delete native.interpolationUnchangedBytes;
 Object.assign(native,{allocatedLevels:2,layerUploads:4,uploadedBytes,targetAttachmentChecks:15,samplerBindingsVerified:7,samplerDraws:7,samplerTargetClears:7,samplerReadbacks:7,mipEndpointDifferentBytes,mipEndpointIdenticalBytes,midpointAverageBytesMatched,returnBytesIdentical,totalByteComparisons,eventCount:28});
 pixels.forEach((p,i)=>{native["read"+i+"Matches"]=p.length;native["read"+i+"Hash"]=hashes[i];});
 a.application.trace=Array.from({length:28},(_,i)=>i+1);a.application.lastCompletedPhase=28;
 expected.oracleSelfTest.negativeControlsRejected=217;
 delete expected.oracleSelfTest.layerAndCoordinateModeSequenceRequired;delete expected.oracleSelfTest.independentBilinearSamplerOracleVerified;delete expected.oracleSelfTest.linearClampStateRequired;
 Object.assign(expected.oracleSelfTest,{layerAndFractionalLodSequenceRequired:true,independentTrilinearSamplerOracleVerified:true,trilinearClampStateRequired:true,observedEndpointAverageRequired:true});
 equal(r,expected,"complete aggregate and independent trilinear pixel oracle");
 const filterState=s=>s.replace("GL_TEXTURE_MIN_FILTER)==GL_LINEAR","GL_TEXTURE_MIN_FILTER)==GL_LINEAR_MIPMAP_LINEAR").replace("GL_TEXTURE_MAX_LEVEL)==0","GL_TEXTURE_MAX_LEVEL)==1");
 const checks=priorSites.checks.map(c=>({id:c.id,expression:c.id===14?filterState(c.expression.replace("selectedOffset==offset&&epoch==2*offset+layer","selectedLodHalf==lodHalf&&lodHalf>=0&&lodHalf<=2&&epoch==2*lodHalf+layer")):c.id===32?c.expression.replace("GL_TEXTURE_IMMUTABLE_LEVELS)==1","GL_TEXTURE_IMMUTABLE_LEVELS)==2"):c.id===33?filterState(c.expression):c.id===38?c.expression.replaceAll("offsetLocation","lodHalfLocation"):c.id===41?"images[0][i]==images[6][i]":c.id===42?"sum0%2==0&&sum1%2==0&&2*images[4][i]==sum0&&2*images[1][i]==sum1":c.id===43?"s.v[F_TOTAL_BYTE_COMPARISONS]==1792&&s.v[F_LAYER_UPLOADS]==4&&s.v[F_UPLOADED_BYTES]==640&&s.v[F_MIP_ENDPOINT_DIFFERENT_BYTES]==376&&s.v[F_MIP_ENDPOINT_IDENTICAL_BYTES]==136&&s.v[F_MIDPOINT_AVERAGE_BYTES_MATCHED]==512&&s.v[F_SAMPLER_DRAWS]==7&&s.v[F_SAMPLER_READBACKS]==7&&eglGetCurrentContext()==ctx":c.expression}));
 equal(sites,{schema:1,description:"Batch97 explicit fractional LOD GL_LINEAR_MIPMAP_LINEAR array sampling; clamp edges; no array source FBO",checks,nativeCheckpointOffset:3,expectedTraceLength:28,side:8,layers:2,levels:2,layerLodHalfSequence,uploadedBytes,mipEndpointDifferentBytes,mipEndpointIdenticalBytes,midpointAverageBytesMatched,hashes},"independently derived source map");
 assert(checks.length===52&&Object.keys(native).length===61,"exact report and source schema");
 return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,levels:sizes,layers:2,layerLodHalfSequence,uploadedBytes,readbacks:7,totalByteComparisons,expectedBytesMatched:totalByteComparisons,hashes,mipEndpointDifferentBytes,mipEndpointIdenticalBytes,midpointAverageBytesMatched,returnBytesIdentical,events:28,checkpointCount:32,fractionalLodTrilinearArraySamplingVerified:true,generalArrayFilteringVerified:false,implicitDerivativeLodVerified:false,nativeArm64RuntimeVerified:false,directArrayFboRepairVerified:false,gameTextureLayerPathTested:false,sharedGameplayVerified:false,batch93ExactAcceptanceRemainsFalse:true,batch94ExplicitLodAcceptanceUnchanged:true,batch95GeneratedLodAcceptanceUnchanged:true,batch96LinearAcceptanceUnchanged:true,freshExecution:false};
}

function checkArmAppTextureLayersTrilinearFilterArchiveNegatives(r,prior,priorSites,sites){
 const clone=x=>JSON.parse(JSON.stringify(x));let rejected=0;
 function reject(a,b){let failed=false;try{verifyArmAppTextureLayersTrilinearFilterArchive(a,prior,priorSites,b)}catch(e){failed=true;}if(!failed)throw Error("Batch97 archive mutation accepted");rejected++;}
 function walk(x,path,kind){
  if(x!==null&&typeof x==="object"){for(const k of Object.keys(x))walk(x[k],[...path,k],kind);return;}
  const a=kind===0?clone(r):r,b=kind===1?clone(sites):sites,root=kind===0?a:b,parent=path.slice(0,-1).reduce((v,k)=>v[k],root),key=path[path.length-1];
  parent[key]=typeof x==="boolean"?!x:typeof x==="number"?x+1:x===null?1:x+"-mutated";reject(a,b);
 }
 walk(r,[],0);walk(sites,[],1);
 for(const mutate of [a=>{a.nativeArm64Verified=true;a.nativeArmGuestBootVerified=true;},a=>{a.arrayMipmappingVerified=true;a.arrayFilteringVerified=true;},a=>{a.batch93ExactAcceptanceRemainsFalse=false;a.nativeLayerAttachmentSwitchingVerified=true;},a=>{a.application.native.read1Hash=a.application.native.read3Hash;a.application.native.midpointAverageBytesMatched=512;},a=>{a.application.native.mipEndpointDifferentBytes=0;a.application.native.mipEndpointIdenticalBytes=512;},a=>{a.application.native.midpointAverageBytesMatched=511;},a=>{a.application.native.rawPixelBytes=[255];},a=>{a.application.native.read6Hash=a.application.native.read1Hash;a.application.native.returnBytesIdentical=256;},a=>{a.instrumentationStatus.checkpointCount=30;a.instrumentationStatus.lastNativePhase=26;a.application.trace.pop();a.application.trace.pop();}]){const x=clone(r);mutate(x.aggregate);reject(x,sites);}
 for(const mutate of [s=>s.layerLodHalfSequence[1]=[1,0],s=>s.checks[13].expression=s.checks[13].expression.replace("GL_LINEAR_MIPMAP_LINEAR","GL_LINEAR_MIPMAP_NEAREST"),s=>s.checks[41].expression=s.checks[41].expression.replace("2*images[1][i]==sum1","2*images[4][i]==sum1"),s=>s.hashes.reverse(),s=>s.checks.pop()]){const x=clone(sites);mutate(x);reject(r,x);}
 return rejected;
}

const armAppTextureLayersTrilinearFilterRecord=JSON.parse(readFileSync(new URL("./evidence/47704043270.json",import.meta.url),"utf8"));
const armAppTextureLayersTrilinearFilterSites=JSON.parse(readFileSync(new URL("./evidence/batch97-diagnostic-sites.json",import.meta.url),"utf8"));
const armAppTextureLayersTrilinearFilterArchive=verifyArmAppTextureLayersTrilinearFilterArchive(armAppTextureLayersTrilinearFilterRecord,armAppTextureLayersLinearFilterRecord,armAppTextureLayersLinearFilterSites,armAppTextureLayersTrilinearFilterSites);
const armAppTextureLayersTrilinearFilterNegatives=checkArmAppTextureLayersTrilinearFilterArchiveNegatives(armAppTextureLayersTrilinearFilterRecord,armAppTextureLayersLinearFilterRecord,armAppTextureLayersLinearFilterSites,armAppTextureLayersTrilinearFilterSites);

function verifyArmAppTextureLayersImplicitLodArchive(r,prior,priorSites,sites){
 const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP IMPLICIT ARRAY LOD: "+msg)};
 const clone=x=>JSON.parse(JSON.stringify(x)),canon=x=>x===null||typeof x!=="object"?x:Array.isArray(x)?x.map(canon):Object.fromEntries(Object.keys(x).sort().map(k=>[k,canon(x[k])]));
 const equal=(a,b,msg)=>assert(JSON.stringify(canon(a))===JSON.stringify(canon(b)),msg);
 assert(prior.run===47704043270&&prior.aggregate.fractionalLodTrilinearArraySamplingVerified===true&&prior.aggregate.arrayFilteringVerified===false&&prior.aggregate.batch93ExactAcceptanceRemainsFalse===true,"independent Batch97 explicit fractional LOD and unchanged direct-path failure");
 const expected=clone(prior),a=expected.aggregate,run=47706125482,sourceRevision="9a0ceee91e5d0bafe06111742b15d1e94ef4913a";
 Object.assign(expected,{run,job:146260967550,sourceRevision});
 delete a.translatedArm64TrilinearArraySamplingVerified;delete a.fractionalLodTrilinearArraySamplingVerified;
 Object.assign(a,{run:String(run),sourceRevision,evidenceKind:"owned_single_x86_64_app_translated_arm64_texture_layers_implicit_lod",translatedArm64ImplicitArrayLodVerified:true,implicitGradientArrayLodVerified:true,batch97TrilinearAcceptanceUnchanged:true,outcome:"arm64_app_native_implicit_gradient_array_lod_via_translation_verified"});
 Object.assign(a.packageIdentity,{librarySha256:"2a4736e6a4ed0c08ae14ab48d0cd09da1c6c164491577fefb88832589c732dae",apkSha256:"ee6fc6f3e527a1d63f51004c73b9e71a6b3dbb512010aea10c5c38c745799449"});
 // Derive nominal mip choice from the known coordinate footprint.
 const sizes=[8,4],textures=Array.from({length:2},(_,layer)=>sizes.map((n,level)=>Array.from({length:n*n},(_,i)=>{const x=i%n,y=Math.floor(i/n);return [16+96*layer+40*level+8*x,24+96*layer+40*level+8*y,32+96*layer+40*level+8*x+8*y,255]})));
 const modes=[{scale:.5,explicitLevel:null},{scale:2,explicitLevel:null},{scale:2,explicitLevel:1}];
 const nominalLevels=modes.map(({scale,explicitLevel})=>explicitLevel??Math.max(0,Math.min(1,Math.round(Math.log2(scale)))));
 equal(nominalLevels,[0,1,1],"independent nominal level selection");
 const layerModeSequence=[[0,0],[1,1],[0,2],[1,0],[0,1],[1,2],[0,0]],modeDefinitions=["implicit_scale_0.5","implicit_scale_2","explicit_lod_1_scale_2"];
 const pixels=layerModeSequence.map(([layer,mode])=>{const level=nominalLevels[mode],size=sizes[level],scale=modes[mode].scale,nearest=i=>Math.max(0,Math.min(size-1,Math.floor((i+.5)*scale*size/8)));return Array.from({length:64},(_,i)=>textures[layer][level][size*nearest(Math.floor(i/8))+nearest(i%8)]).flat()});
 const hashes=pixels.map(p=>p.reduce((h,b)=>Math.imul(h^b,16777619)>>>0,2166136261));
 const changed=(p,q)=>p.reduce((n,v,i)=>n+(v!==q[i]?1:0),0);
 const gradientModeDifferentBytes=changed(pixels[0],pixels[4])+changed(pixels[3],pixels[1]),gradientModeIdenticalBytes=512-gradientModeDifferentBytes,implicitExplicitHighBytesMatched=512-changed(pixels[4],pixels[2])-changed(pixels[1],pixels[5]),returnBytesIdentical=256-changed(pixels[0],pixels[6]),uploadedBytes=textures.flat().reduce((n,p)=>n+p.length*4,0),totalByteComparisons=pixels.reduce((n,p)=>n+p.length,0);
 assert(new Set(hashes).size===4&&gradientModeDifferentBytes===384&&gradientModeIdenticalBytes===128&&implicitExplicitHighBytesMatched===512&&returnBytesIdentical===256,"distinct layer and gradient observations, exact high-reference agreement, return");
 const native=a.application.native;
 delete native.mipEndpointDifferentBytes;delete native.mipEndpointIdenticalBytes;delete native.midpointAverageBytesMatched;
 Object.assign(native,{uploadedBytes,gradientModeDifferentBytes,gradientModeIdenticalBytes,implicitExplicitHighBytesMatched,returnBytesIdentical,totalByteComparisons});
 pixels.forEach((p,i)=>{native["read"+i+"Matches"]=p.length;native["read"+i+"Hash"]=hashes[i];});
 expected.oracleSelfTest.negativeControlsRejected=219;
 delete expected.oracleSelfTest.layerAndFractionalLodSequenceRequired;delete expected.oracleSelfTest.independentTrilinearSamplerOracleVerified;delete expected.oracleSelfTest.trilinearClampStateRequired;delete expected.oracleSelfTest.observedEndpointAverageRequired;
 Object.assign(expected.oracleSelfTest,{layerAndGradientModeSequenceRequired:true,independentImplicitLodSamplerOracleVerified:true,nearestMipClampStateRequired:true,observedImplicitExplicitHighAgreementRequired:true});
 equal(r,expected,"complete aggregate and independent derivative-footprint/nearest pixel oracle");
 const filterState=s=>s.replace("GL_LINEAR_MIPMAP_LINEAR","GL_NEAREST_MIPMAP_NEAREST").replace("GL_TEXTURE_MAG_FILTER)==GL_LINEAR","GL_TEXTURE_MAG_FILTER)==GL_NEAREST");
 const checks=priorSites.checks.map(c=>({id:c.id,expression:c.id===14?filterState(c.expression.replace("selectedLodHalf==lodHalf&&lodHalf>=0&&lodHalf<=2&&epoch==2*lodHalf+layer","selectedMode==mode&&mode>=0&&mode<=2&&epoch==2*mode+layer")):c.id===33?filterState(c.expression):c.id===38?c.expression.replaceAll("lodHalfLocation","modeLocation"):c.id===42?"images[4][i]==images[2][i]&&images[1][i]==images[5][i]":c.id===43?"s.v[F_TOTAL_BYTE_COMPARISONS]==1792&&s.v[F_LAYER_UPLOADS]==4&&s.v[F_UPLOADED_BYTES]==640&&s.v[F_GRADIENT_MODE_DIFFERENT_BYTES]==384&&s.v[F_GRADIENT_MODE_IDENTICAL_BYTES]==128&&s.v[F_IMPLICIT_EXPLICIT_HIGH_BYTES_MATCHED]==512&&s.v[F_SAMPLER_DRAWS]==7&&s.v[F_SAMPLER_READBACKS]==7&&eglGetCurrentContext()==ctx":c.expression}));
 equal(sites,{schema:1,description:"Batch98 implicit texture derivative LOD and explicit high reference; nearest mip and clamp; no array source FBO",checks,nativeCheckpointOffset:3,expectedTraceLength:28,side:8,layers:2,levels:2,layerModeSequence,modeDefinitions,uploadedBytes,gradientModeDifferentBytes,gradientModeIdenticalBytes,implicitExplicitHighBytesMatched,hashes},"independently derived source map");
 assert(checks.length===52&&Object.keys(native).length===61,"exact report and source schema");
 return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,levels:sizes,layers:2,layerModeSequence,modeDefinitions,nominalLevels,uploadedBytes,readbacks:7,totalByteComparisons,expectedBytesMatched:totalByteComparisons,hashes,gradientModeDifferentBytes,gradientModeIdenticalBytes,implicitExplicitHighBytesMatched,returnBytesIdentical,events:28,checkpointCount:32,implicitGradientArrayLodVerified:true,actualDerivativesMeasured:false,generalImplicitLodVerified:false,generalArrayFilteringVerified:false,nativeArm64RuntimeVerified:false,directArrayFboRepairVerified:false,gameTextureLayerPathTested:false,sharedGameplayVerified:false,batch93ExactAcceptanceRemainsFalse:true,batch94ExplicitLodAcceptanceUnchanged:true,batch95GeneratedLodAcceptanceUnchanged:true,batch96LinearAcceptanceUnchanged:true,batch97TrilinearAcceptanceUnchanged:true,freshExecution:false};
}

function checkArmAppTextureLayersImplicitLodArchiveNegatives(r,prior,priorSites,sites){
 const clone=x=>JSON.parse(JSON.stringify(x));let rejected=0;
 function reject(a,b,label){
  if(JSON.stringify(a)===JSON.stringify(r)&&JSON.stringify(b)===JSON.stringify(sites))throw Error("Batch98 ineffective mutation: "+label);
  let failed=false;try{verifyArmAppTextureLayersImplicitLodArchive(a,prior,priorSites,b)}catch(e){failed=true;}if(!failed)throw Error("Batch98 archive mutation accepted: "+label);rejected++;
 }
 function walk(x,path,kind){
  if(x!==null&&typeof x==="object"){for(const k of Object.keys(x))walk(x[k],[...path,k],kind);return;}
  const a=kind===0?clone(r):r,b=kind===1?clone(sites):sites,root=kind===0?a:b,parent=path.slice(0,-1).reduce((v,k)=>v[k],root),key=path[path.length-1];
  parent[key]=typeof x==="boolean"?!x:typeof x==="number"?x+1:x===null?1:x+"-mutated";reject(a,b,kind+":"+path.join("."));
 }
 walk(r,[],0);walk(sites,[],1);
 for(const [i,mutate] of [a=>{a.nativeArm64Verified=true;a.nativeArmGuestBootVerified=true;},a=>{a.arrayMipmappingVerified=true;a.arrayFilteringVerified=true;},a=>{a.batch93ExactAcceptanceRemainsFalse=false;a.nativeLayerAttachmentSwitchingVerified=true;},a=>{a.application.native.read1Hash=a.application.native.read3Hash;a.application.native.implicitExplicitHighBytesMatched=512;},a=>{a.application.native.gradientModeDifferentBytes=0;a.application.native.gradientModeIdenticalBytes=512;},a=>{a.application.native.implicitExplicitHighBytesMatched=511;},a=>{a.application.native.rawPixelBytes=[255];},a=>{a.application.native.read6Hash=a.application.native.read1Hash;a.application.native.returnBytesIdentical=256;},a=>{a.actualDerivativesMeasured=true;},a=>{a.application.native.read2Hash=a.application.native.read1Hash;a.application.native.read4Hash=a.application.native.read1Hash;}].entries()){const x=clone(r);mutate(x.aggregate);reject(x,sites,"aggregate "+i);}
 // The expected sequence is palindromic. Reversal is a no-op; exchange
 // two different values instead, and require every mutation to alter input.
 for(const [i,mutate] of [s=>s.layerModeSequence[1]=[1,0],s=>s.modeDefinitions[2]="implicit_scale_2",s=>s.checks[13].expression=s.checks[13].expression.replace("GL_NEAREST_MIPMAP_NEAREST","GL_NEAREST"),s=>s.checks[41].expression=s.checks[41].expression.replace("images[1][i]==images[5][i]","images[4][i]==images[5][i]"),s=>{[s.hashes[0],s.hashes[1]]=[s.hashes[1],s.hashes[0]];},s=>s.checks.pop()].entries()){const x=clone(sites);mutate(x);reject(r,x,"sites "+i);}
 return rejected;
}

const armAppTextureLayersImplicitLodRecord=JSON.parse(readFileSync(new URL("./evidence/47706125482.json",import.meta.url),"utf8"));
const armAppTextureLayersImplicitLodSites=JSON.parse(readFileSync(new URL("./evidence/batch98-diagnostic-sites.json",import.meta.url),"utf8"));
const armAppTextureLayersImplicitLodArchive=verifyArmAppTextureLayersImplicitLodArchive(armAppTextureLayersImplicitLodRecord,armAppTextureLayersTrilinearFilterRecord,armAppTextureLayersTrilinearFilterSites,armAppTextureLayersImplicitLodSites);
const armAppTextureLayersImplicitLodNegatives=checkArmAppTextureLayersImplicitLodArchiveNegatives(armAppTextureLayersImplicitLodRecord,armAppTextureLayersTrilinearFilterRecord,armAppTextureLayersTrilinearFilterSites,armAppTextureLayersImplicitLodSites);

function verifyArmAppTextureLayersSamplerOverrideArchive(r,prior,priorSites,sites){
 const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP ARRAY SAMPLER OVERRIDE: "+msg)};
 const clone=x=>JSON.parse(JSON.stringify(x)),canon=x=>x===null||typeof x!=="object"?x:Array.isArray(x)?x.map(canon):Object.fromEntries(Object.keys(x).sort().map(k=>[k,canon(x[k])]));
 const equal=(a,b,msg)=>assert(JSON.stringify(canon(a))===JSON.stringify(canon(b)),msg);
 assert(prior.run===47706125482&&prior.aggregate.implicitGradientArrayLodVerified===true&&prior.aggregate.arrayFilteringVerified===false&&prior.aggregate.batch93ExactAcceptanceRemainsFalse===true,"prior Batch98 acceptance unchanged");
 const expected=clone(prior),a=expected.aggregate,run=47708312716,sourceRevision="6bc10b9a8d8fcfa083f04accb1334486a1a8d0d8";
 Object.assign(expected,{run,job:146267859187,sourceRevision});
 delete a.translatedArm64ImplicitArrayLodVerified;delete a.implicitGradientArrayLodVerified;
 Object.assign(a,{run:String(run),sourceRevision,evidenceKind:"owned_single_x86_64_app_translated_arm64_texture_layers_sampler_override",translatedArm64SamplerObjectOverrideVerified:true,arraySamplerObjectOverrideRestorationVerified:true,batch98ImplicitLodAcceptanceUnchanged:true,outcome:"arm64_app_native_array_sampler_object_override_restoration_via_translation_verified"});
 a.publicSdkInventory.availableGiBAtStart=83;
 Object.assign(a.packageIdentity,{librarySha256:"3273e6952527bcbddc6ea90d4faf4d1a01a2ff3b4abe81dcf0d73519a520dd16",apkSha256:"9b43624faf3fb9e55a1a5e4b7f4c8b91ae90f8edebf24554ed08be7c67387647"});
 // Rebuild both source layers and evaluate the same normalized coordinates
 // with either nearest or linear filtering, independently of native counters.
 const side=8,coordinateOffsetPixels=.25,clamp=i=>Math.max(0,Math.min(side-1,i));
 const textures=Array.from({length:2},(_,l)=>Array.from({length:side*side},(_,i)=>{const x=i%side,y=Math.floor(i/side);return [16+112*l+4*x,32+112*l+4*y,48+128*l+4*x+4*y,255]}));
 function sample(layer,bound,x,y){
  const sx=x+coordinateOffsetPixels,sy=y+coordinateOffsetPixels,ix=Math.floor(sx),iy=Math.floor(sy),tx=sx-ix,ty=sy-iy;
  const q=(u,v)=>textures[layer][side*clamp(v)+clamp(u)];
  if(!bound)return q(Math.floor(sx+.5),Math.floor(sy+.5));
  return Array.from({length:4},(_,k)=>(1-ty)*((1-tx)*q(ix,iy)[k]+tx*q(ix+1,iy)[k])+ty*((1-tx)*q(ix,iy+1)[k]+tx*q(ix+1,iy+1)[k]));
 }
 const layerSamplerSequence=[[0,0],[1,0],[0,1],[1,1],[0,0],[1,0],[0,1]];
 const pixels=layerSamplerSequence.map(([layer,bound])=>Array.from({length:64},(_,i)=>sample(layer,bound,i%side,Math.floor(i/side))).flat());
 assert(pixels.every(p=>p.every(v=>Number.isInteger(v)&&v>=0&&v<=255)),"integer byte oracle");
 const hashes=pixels.map(p=>p.reduce((h,b)=>Math.imul(h^b,16777619)>>>0,2166136261));
 const changed=(p,q)=>p.reduce((n,v,i)=>n+(v!==q[i]?1:0),0);
 const overrideChangedBytes=changed(pixels[0],pixels[2])+changed(pixels[1],pixels[3]),overrideUnchangedBytes=512-overrideChangedBytes,returnBytesIdentical=512-changed(pixels[0],pixels[4])-changed(pixels[1],pixels[5]),samplerRebindBytesIdentical=256-changed(pixels[2],pixels[6]),uploadedBytes=textures.reduce((n,p)=>n+p.length*4,0),totalByteComparisons=pixels.reduce((n,p)=>n+p.length,0);
 const modes=layerSamplerSequence.map(x=>x[1]),samplerBindingChanges=modes.reduce((n,v,i)=>n+(v!==(i===0?0:modes[i-1])?1:0),0),samplerBoundDraws=modes.reduce((s,v)=>s+v,0),samplerUnboundDraws=modes.length-samplerBoundDraws,samplerParameterChecks=1+modes.length;
 assert(new Set(hashes).size===4&&overrideChangedBytes===350&&overrideUnchangedBytes===162&&returnBytesIdentical===512&&samplerRebindBytesIdentical===256&&samplerBindingChanges===3&&samplerBoundDraws===3&&samplerUnboundDraws===4,"override, both layer restorations, rebind and independent state transitions");
 const native=a.application.native;
 delete native.gradientModeDifferentBytes;delete native.gradientModeIdenticalBytes;delete native.implicitExplicitHighBytesMatched;
 Object.assign(native,{allocatedLevels:1,layerUploads:2,uploadedBytes,samplerUniformsLocated:2,samplerObjectsCreated:1,samplerParameterChecks,samplerBindingChanges,samplerBoundDraws,samplerUnboundDraws,overrideChangedBytes,overrideUnchangedBytes,returnBytesIdentical,samplerRebindBytesIdentical,totalByteComparisons,glObjectsDeleted:8,samplerObjectDeleted:1});
 pixels.forEach((p,i)=>{native["read"+i+"Matches"]=p.length;native["read"+i+"Hash"]=hashes[i];});
 expected.oracleSelfTest.negativeControlsRejected=237;
 delete expected.oracleSelfTest.layerAndGradientModeSequenceRequired;delete expected.oracleSelfTest.independentImplicitLodSamplerOracleVerified;delete expected.oracleSelfTest.nearestMipClampStateRequired;delete expected.oracleSelfTest.observedImplicitExplicitHighAgreementRequired;
 Object.assign(expected.oracleSelfTest,{layerAndSamplerBindingSequenceRequired:true,independentSamplerOverrideOracleVerified:true,unchangedNearestTextureAndLinearSamplerRequired:true,observedUnbindAndRebindAgreementRequired:true});
 equal(r,expected,"complete aggregate and independent quarter-texel sampler oracle");
 const nearest=s=>s.replaceAll("GL_LINEAR","GL_NEAREST");
 const checks=priorSites.checks.flatMap(c=>c.id===14?["glIsSampler(sampler)&&sampler_value(sampler,GL_TEXTURE_MIN_FILTER)==GL_LINEAR&&sampler_value(sampler,GL_TEXTURE_MAG_FILTER)==GL_LINEAR&&sampler_value(sampler,GL_TEXTURE_WRAP_S)==GL_CLAMP_TO_EDGE&&sampler_value(sampler,GL_TEXTURE_WRAP_T)==GL_CLAMP_TO_EDGE","useSampler>=0&&useSampler<=1&&epoch==2*useSampler+layer&&get_int(GL_ACTIVE_TEXTURE)==GL_TEXTURE0","previous==0||previous==sampler",nearest(c.expression.replace("selected==layer&&selectedOffset==offset&&epoch==2*offset+layer&&unit==0","selected==layer&&unit==0").replace("get_int(GL_SAMPLER_BINDING)==0","(GLuint)get_int(GL_SAMPLER_BINDING)==desired"))]:c.id===33?[nearest(c.expression)]:c.id===38?["unitLocation>=0&&layerLocation>=0&&unitLocation!=layerLocation","sampler!=0&&glIsSampler(sampler)&&get_int(GL_SAMPLER_BINDING)==0"]:c.id===41?["images[0][i]==images[4][i]&&images[1][i]==images[5][i]","images[2][i]==images[6][i]"]:c.id===43?["s.v[F_TOTAL_BYTE_COMPARISONS]==1792&&s.v[F_LAYER_UPLOADS]==2&&s.v[F_UPLOADED_BYTES]==512&&s.v[F_SAMPLER_OBJECTS_CREATED]==1&&s.v[F_SAMPLER_PARAMETER_CHECKS]==8&&s.v[F_SAMPLER_BINDING_CHANGES]==3&&s.v[F_SAMPLER_BOUND_DRAWS]==3&&s.v[F_SAMPLER_UNBOUND_DRAWS]==4&&s.v[F_OVERRIDE_CHANGED_BYTES]==350&&s.v[F_OVERRIDE_UNCHANGED_BYTES]==162&&s.v[F_RETURN_BYTES_IDENTICAL]==512&&s.v[F_SAMPLER_REBIND_BYTES_IDENTICAL]==256&&s.v[F_SAMPLER_DRAWS]==7&&s.v[F_SAMPLER_READBACKS]==7&&eglGetCurrentContext()==ctx","(GLuint)get_int(GL_SAMPLER_BINDING)==sampler"]:c.id===44?[c.expression+"&&get_int(GL_SAMPLER_BINDING)==0"]:c.id===45?[c.expression+"&&!glIsSampler(sampler)"]:[c.expression]).map((expression,i)=>({id:i+1,expression}));
 equal(sites,{schema:1,description:"Batch99 GL_NEAREST array texture with GL_LINEAR sampler object override; same quarter-texel coordinates; unbind and rebind",checks,nativeCheckpointOffset:3,expectedTraceLength:28,side,layers:2,levels:1,layerSamplerSequence,coordinateOffsetPixels,samplerBindingChanges,uploadedBytes,overrideChangedBytes,overrideUnchangedBytes,returnBytesIdentical,samplerRebindBytesIdentical,hashes},"independently derived source map from Batch96");
 assert(checks.length===58&&Object.keys(native).length===67,"exact report and source schema");
 return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,levels:[8],layers:2,layerSamplerSequence,coordinateOffsetPixels,uploadedBytes,readbacks:7,totalByteComparisons,expectedBytesMatched:totalByteComparisons,hashes,samplerBindingChanges,samplerBoundDraws,samplerUnboundDraws,samplerParameterChecks,overrideChangedBytes,overrideUnchangedBytes,returnBytesIdentical,samplerRebindBytesIdentical,events:28,checkpointCount:32,arraySamplerObjectOverrideRestorationVerified:true,multiUnitSamplerIsolationVerified:false,generalArrayFilteringVerified:false,nativeArm64RuntimeVerified:false,directArrayFboRepairVerified:false,gameTextureLayerPathTested:false,sharedGameplayVerified:false,batch93ExactAcceptanceRemainsFalse:true,batch94ExplicitLodAcceptanceUnchanged:true,batch95GeneratedLodAcceptanceUnchanged:true,batch96LinearAcceptanceUnchanged:true,batch97TrilinearAcceptanceUnchanged:true,batch98ImplicitLodAcceptanceUnchanged:true,freshExecution:false};
}

function checkArmAppTextureLayersSamplerOverrideArchiveNegatives(r,prior,priorSites,sites){
 const clone=x=>JSON.parse(JSON.stringify(x));let rejected=0;
 function reject(a,b,label){
  if(JSON.stringify(a)===JSON.stringify(r)&&JSON.stringify(b)===JSON.stringify(sites))throw Error("Batch99 ineffective mutation: "+label);
  let failed=false;try{verifyArmAppTextureLayersSamplerOverrideArchive(a,prior,priorSites,b)}catch(e){failed=true;}if(!failed)throw Error("Batch99 archive mutation accepted: "+label);rejected++;
 }
 function walk(x,path,kind){
  if(x!==null&&typeof x==="object"){for(const k of Object.keys(x))walk(x[k],[...path,k],kind);return;}
  const a=kind===0?clone(r):r,b=kind===1?clone(sites):sites,root=kind===0?a:b,parent=path.slice(0,-1).reduce((v,k)=>v[k],root),key=path[path.length-1];
  parent[key]=typeof x==="boolean"?!x:typeof x==="number"?x+1:x===null?1:x+"-mutated";reject(a,b,kind+":"+path.join("."));
 }
 walk(r,[],0);walk(sites,[],1);
 for(const [i,mutate] of [a=>{a.nativeArm64Verified=true;a.nativeArmGuestBootVerified=true;},a=>{a.arrayMipmappingVerified=true;a.arrayFilteringVerified=true;},a=>{a.batch93ExactAcceptanceRemainsFalse=false;a.nativeLayerAttachmentSwitchingVerified=true;},a=>{a.application.native.read2Hash=a.application.native.read0Hash;a.application.native.read3Hash=a.application.native.read1Hash;},a=>{a.application.native.overrideChangedBytes=0;a.application.native.overrideUnchangedBytes=512;},a=>{a.application.native.returnBytesIdentical=256;},a=>{a.application.native.rawPixelBytes=[255];},a=>{a.application.native.read6Hash=a.application.native.read0Hash;a.application.native.samplerRebindBytesIdentical=256;},a=>{a.multiUnitSamplerIsolationVerified=true;},a=>{a.application.native.samplerBindingChanges=2;a.application.native.samplerBoundDraws=4;a.application.native.samplerUnboundDraws=3;},a=>{a.application.native.samplerObjectDeleted=0;a.application.native.glObjectsDeleted=7;},a=>{a.application.native.read5Hash=a.application.native.read3Hash;a.application.native.returnBytesIdentical=512;}].entries()){const x=clone(r);mutate(x.aggregate);reject(x,sites,"aggregate "+i);}
 for(const [i,mutate] of [s=>s.layerSamplerSequence[1]=[1,1],s=>s.coordinateOffsetPixels=.5,s=>s.checks[13].expression=s.checks[13].expression.replace("GL_LINEAR","GL_NEAREST"),s=>s.checks[16].expression=s.checks[16].expression.replace("==desired","==sampler"),s=>s.checks[44].expression=s.checks[44].expression.replace("images[1][i]==images[5][i]","images[1][i]==images[1][i]"),s=>{[s.hashes[0],s.hashes[1]]=[s.hashes[1],s.hashes[0]];},s=>s.checks.pop()].entries()){const x=clone(sites);mutate(x);reject(r,x,"sites "+i);}
 return rejected;
}

const armAppTextureLayersSamplerOverrideRecord=JSON.parse(readFileSync(new URL("./evidence/47708312716.json",import.meta.url),"utf8"));
const armAppTextureLayersSamplerOverrideSites=JSON.parse(readFileSync(new URL("./evidence/batch99-diagnostic-sites.json",import.meta.url),"utf8"));
const armAppTextureLayersSamplerOverrideArchive=verifyArmAppTextureLayersSamplerOverrideArchive(armAppTextureLayersSamplerOverrideRecord,armAppTextureLayersImplicitLodRecord,armAppTextureLayersLinearFilterSites,armAppTextureLayersSamplerOverrideSites);
const armAppTextureLayersSamplerOverrideNegatives=checkArmAppTextureLayersSamplerOverrideArchiveNegatives(armAppTextureLayersSamplerOverrideRecord,armAppTextureLayersImplicitLodRecord,armAppTextureLayersLinearFilterSites,armAppTextureLayersSamplerOverrideSites);

function verifyArmAppTextureLayersMultiUnitSamplerArchive(r,prior,priorSites,sites){
 const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP MULTI UNIT SAMPLER: "+msg)};
 const clone=x=>JSON.parse(JSON.stringify(x)),canon=x=>x===null||typeof x!=="object"?x:Array.isArray(x)?x.map(canon):Object.fromEntries(Object.keys(x).sort().map(k=>[k,canon(x[k])]));
 const equal=(a,b,msg)=>assert(JSON.stringify(canon(a))===JSON.stringify(canon(b)),msg);
 assert(prior.run===47708312716&&prior.aggregate.arraySamplerObjectOverrideRestorationVerified===true&&prior.aggregate.arrayFilteringVerified===false&&prior.aggregate.batch93ExactAcceptanceRemainsFalse===true,"prior single-unit acceptance unchanged");
 const expected=clone(prior),a=expected.aggregate,run=47710252656,sourceRevision="f479723b3e866b7d5d173d69a55ca7e525341cbc";
 Object.assign(expected,{run,job:146274029181,sourceRevision});
 delete a.translatedArm64SamplerObjectOverrideVerified;delete a.arraySamplerObjectOverrideRestorationVerified;
 Object.assign(a,{run:String(run),sourceRevision,evidenceKind:"owned_single_x86_64_app_translated_arm64_texture_layers_multi_unit_sampler",translatedArm64MultiUnitSamplerIsolationVerified:true,arrayMultiUnitSamplerIsolationVerified:true,batch99SamplerOverrideAcceptanceUnchanged:true,outcome:"arm64_app_native_array_multi_unit_sampler_isolation_via_translation_verified"});
 Object.assign(a.packageIdentity,{librarySha256:"2722d1c58ec0aeb63eb08f2c6bb0015a88e4031bd2c958e25d7d3ff7e6ce5863",apkSha256:"6f4357ec5d4412b9a3ab485f91353da9cde38f3d693506fe64be552c692e1901"});
 // Independent byte oracle: explicit source image, normalized quarter-texel
 // coordinates, nearest or separable bilinear weights, opposite layers.
 const side=8,coordinateOffsetPixels=.25,clamp=i=>Math.max(0,Math.min(side-1,i));
 const textures=Array.from({length:2},(_,l)=>Array.from({length:side*side},(_,i)=>{const x=i%side,y=Math.floor(i/side);return [16+112*l+4*x,32+112*l+4*y,48+128*l+4*x+4*y,255]}));
 function sample(layer,binding,x,y){
  const sx=x+coordinateOffsetPixels,sy=y+coordinateOffsetPixels,ix=Math.floor(sx),iy=Math.floor(sy),tx=sx-ix,ty=sy-iy;
  const q=(u,v)=>textures[layer][side*clamp(v)+clamp(u)];
  if(binding!==2)return q(Math.floor(sx+.5),Math.floor(sy+.5));
  return Array.from({length:4},(_,k)=>(1-ty)*((1-tx)*q(ix,iy)[k]+tx*q(ix+1,iy)[k])+ty*((1-tx)*q(ix,iy+1)[k]+tx*q(ix+1,iy+1)[k]));
 }
 const layerModeSequence=[[0,0],[1,0],[0,1],[1,1],[0,2],[0,1],[0,0]],modeSamplerBindings=[[1,2],[2,1],[0,1]];
 const pixels=layerModeSequence.map(([layer,mode])=>Array.from({length:64},(_,i)=>{const x=i%side,y=Math.floor(i/side),u=sample(layer,modeSamplerBindings[mode][0],x,y),v=sample(1-layer,modeSamplerBindings[mode][1],x,y);return [u[0],u[1],v[0],v[1]]}).flat());
 assert(pixels.every(p=>p.every(v=>Number.isInteger(v)&&v>=0&&v<=255)),"integer byte oracle");
 const hashes=pixels.map(p=>p.reduce((h,b)=>Math.imul(h^b,16777619)>>>0,2166136261));
 const changed=(p,q)=>p.reduce((n,v,i)=>n+(v!==q[i]?1:0),0);
 const swapChangedBytes=changed(pixels[0],pixels[2])+changed(pixels[1],pixels[3]),swapUnchangedBytes=512-swapChangedBytes,isolatedUnitChangedBytes=changed(pixels[2],pixels[4]),otherUnitBytesIdentical=pixels[2].filter((v,i)=>i%4>=2&&v===pixels[4][i]).length,returnBytesIdentical=512-changed(pixels[0],pixels[6])-changed(pixels[2],pixels[5]),uploadedBytes=textures.reduce((n,p)=>n+p.length*4,0),totalByteComparisons=pixels.reduce((n,p)=>n+p.length,0);
 const modes=layerModeSequence.map(([,mode])=>modeSamplerBindings[mode]),changes=[0,1].map(u=>modes.reduce((n,v,i)=>n+(v[u]!==(i===0?0:modes[i-1][u])?1:0),0)),[unit0BindingChanges,unit1BindingChanges]=changes,samplerBindingChanges=unit0BindingChanges+unit1BindingChanges,dualUnitDraws=modes.length,unitBindingChecks=2*dualUnitDraws,oneUnitUnboundDraws=modes.filter(v=>v.includes(0)).length,bothUnitsBoundDraws=dualUnitDraws-oneUnitUnboundDraws,samplerParameterChecks=2*(1+dualUnitDraws);
 assert(new Set(hashes).size===5&&swapChangedBytes===448&&swapUnchangedBytes===64&&isolatedUnitChangedBytes===112&&otherUnitBytesIdentical===128&&returnBytesIdentical===512&&unit0BindingChanges===5&&unit1BindingChanges===3&&samplerBindingChanges===8&&oneUnitUnboundDraws===1&&bothUnitsBoundDraws===6,"distinct swapped samples, isolated first unit, second unit untouched, and restoration");
 assert(pixels[2].every((v,i)=>(v!==pixels[4][i])===(i%4<2&&(i%4===0?(Math.floor(i/4)%side)<side-1:Math.floor(i/(4*side))<side-1))),"exact isolated change mask");
 const native=a.application.native;
 for(const k of ["samplerBoundDraws","samplerUnboundDraws","samplerRebindBytesIdentical","overrideChangedBytes","overrideUnchangedBytes","samplerObjectDeleted"])delete native[k];
 Object.assign(native,{uploadedBytes,samplerUniformsLocated:3,samplerObjectsCreated:2,samplerParameterChecks,samplerBindingChanges,unit0BindingChanges,unit1BindingChanges,dualUnitDraws,unitBindingChecks,oneUnitUnboundDraws,bothUnitsBoundDraws,swapChangedBytes,swapUnchangedBytes,isolatedUnitChangedBytes,otherUnitBytesIdentical,returnBytesIdentical,totalByteComparisons,glObjectsDeleted:9,samplerObjectsDeleted:2});
 pixels.forEach((p,i)=>{native["read"+i+"Matches"]=p.length;native["read"+i+"Hash"]=hashes[i];});
 expected.oracleSelfTest.negativeControlsRejected=252;
 for(const k of ["layerAndSamplerBindingSequenceRequired","independentSamplerOverrideOracleVerified","unchangedNearestTextureAndLinearSamplerRequired","observedUnbindAndRebindAgreementRequired"])delete expected.oracleSelfTest[k];
 Object.assign(expected.oracleSelfTest,{layerAndUnitSamplerSequenceRequired:true,independentDualUnitSamplerOracleVerified:true,sameTextureDistinctSamplerObjectsRequired:true,observedIsolatedUnitAndReturnAgreementRequired:true});
 equal(r,expected,"complete aggregate and independent simultaneous unit pixel oracle");
 const checks=priorSites.checks.flatMap(c=>{
 switch(c.id){
 case 14:return [c.expression.replaceAll("==GL_LINEAR","==filter")];
 case 15:return ["mode>=0&&mode<=2&&layer>=0&&layer<LAYERS&&epoch==2*mode+layer"];
 case 16:return ["previous==0||previous==samplers[0]||previous==samplers[1]"];
 case 17:return ["get_int(GL_ACTIVE_TEXTURE)==(GLint)(GL_TEXTURE0+u)&&"+c.expression.slice(c.expression.indexOf("(GLuint)get_int(GL_TEXTURE_BINDING_2D_ARRAY)")).replace("==desired&&","==desired[u]&&"),"selected==layer&&unit0==0&&unit1==1&&(GLuint)get_int(GL_CURRENT_PROGRAM)==program&&(GLuint)get_int(GL_VERTEX_ARRAY_BINDING)==vao"];
 case 33:return [c.expression.replace("get_int(GL_MAX_TEXTURE_IMAGE_UNITS)>=1","get_int(GL_MAX_TEXTURE_IMAGE_UNITS)>=2&&get_int(GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS)>=2")];
 case 41:return ["unit0Location>=0&&unit1Location>=0&&layerLocation>=0&&unit0Location!=unit1Location&&unit0Location!=layerLocation&&unit1Location!=layerLocation"];
 case 42:return ["samplers[0]!=0&&samplers[1]!=0&&samplers[0]!=samplers[1]&&glIsSampler(samplers[0])&&glIsSampler(samplers[1])"];
 case 44:return ["get_int(GL_SAMPLER_BINDING)==0",c.expression];
 case 45:return ["images[0][i]==images[6][i]&&images[2][i]==images[5][i]"];
 case 46:return [];
 case 47:return [c.expression,"isolated==(channel<2&&shouldChange)","images[2][i]==images[4][i]"];
 case 48:return ["s.v[F_TOTAL_BYTE_COMPARISONS]==1792&&s.v[F_LAYER_UPLOADS]==2&&s.v[F_UPLOADED_BYTES]==512&&s.v[F_SAMPLER_OBJECTS_CREATED]==2&&s.v[F_SAMPLER_PARAMETER_CHECKS]==16&&s.v[F_SAMPLER_BINDING_CHANGES]==8&&s.v[F_UNIT0_BINDING_CHANGES]==5&&s.v[F_UNIT1_BINDING_CHANGES]==3&&s.v[F_DUAL_UNIT_DRAWS]==7&&s.v[F_UNIT_BINDING_CHECKS]==14&&s.v[F_ONE_UNIT_UNBOUND_DRAWS]==1&&s.v[F_BOTH_UNITS_BOUND_DRAWS]==6&&s.v[F_SWAP_CHANGED_BYTES]==448&&s.v[F_SWAP_UNCHANGED_BYTES]==64&&s.v[F_ISOLATED_UNIT_CHANGED_BYTES]==112&&s.v[F_OTHER_UNIT_BYTES_IDENTICAL]==128&&s.v[F_RETURN_BYTES_IDENTICAL]==512&&s.v[F_SAMPLER_DRAWS]==7&&s.v[F_SAMPLER_READBACKS]==7&&eglGetCurrentContext()==ctx"];
 case 49:return ["(GLuint)get_int(GL_SAMPLER_BINDING)==samplers[u]","get_int(GL_SAMPLER_BINDING)==0&&get_int(GL_TEXTURE_BINDING_2D_ARRAY)==0&&get_int(GL_TEXTURE_BINDING_2D)==0"];
 case 50:return ["get_int(GL_ACTIVE_TEXTURE)==GL_TEXTURE0&&get_int(GL_DRAW_FRAMEBUFFER_BINDING)==0&&get_int(GL_READ_FRAMEBUFFER_BINDING)==0&&get_int(GL_VERTEX_ARRAY_BINDING)==0&&get_int(GL_CURRENT_PROGRAM)==0"];
 case 51:return [c.expression.replace("!glIsSampler(sampler)","!glIsSampler(samplers[0])&&!glIsSampler(samplers[1])")];
 default:return [c.expression];
 }}).map((expression,i)=>({id:i+1,expression}));
 equal(sites,{schema:1,description:"Batch100 same array texture on two simultaneous units with nearest and linear sampler objects; swap, unit0 unbind, and restore",checks,nativeCheckpointOffset:3,expectedTraceLength:28,side,layers:2,levels:1,layerModeSequence,modeSamplerBindings,coordinateOffsetPixels,samplerBindingChanges,unit0BindingChanges,unit1BindingChanges,uploadedBytes,swapChangedBytes,swapUnchangedBytes,isolatedUnitChangedBytes,otherUnitBytesIdentical,returnBytesIdentical,hashes},"independently derived source map from Batch99");
 assert(checks.length===62&&Object.keys(native).length===72,"exact report and source schema");
 return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,levels:[8],layers:2,layerModeSequence,modeSamplerBindings,coordinateOffsetPixels,uploadedBytes,readbacks:7,totalByteComparisons,expectedBytesMatched:totalByteComparisons,hashes,samplerBindingChanges,unit0BindingChanges,unit1BindingChanges,dualUnitDraws,unitBindingChecks,oneUnitUnboundDraws,bothUnitsBoundDraws,samplerParameterChecks,swapChangedBytes,swapUnchangedBytes,isolatedUnitChangedBytes,otherUnitBytesIdentical,returnBytesIdentical,events:28,checkpointCount:32,arrayMultiUnitSamplerIsolationVerified:true,arbitraryMultiUnitSamplerBehaviorVerified:false,generalArrayFilteringVerified:false,nativeArm64RuntimeVerified:false,directArrayFboRepairVerified:false,gameTextureLayerPathTested:false,sharedGameplayVerified:false,batch93ExactAcceptanceRemainsFalse:true,batch94ExplicitLodAcceptanceUnchanged:true,batch95GeneratedLodAcceptanceUnchanged:true,batch96LinearAcceptanceUnchanged:true,batch97TrilinearAcceptanceUnchanged:true,batch98ImplicitLodAcceptanceUnchanged:true,batch99SamplerOverrideAcceptanceUnchanged:true,freshExecution:false};
}

function checkArmAppTextureLayersMultiUnitSamplerArchiveNegatives(r,prior,priorSites,sites){
 const clone=x=>JSON.parse(JSON.stringify(x));let rejected=0;
 function reject(a,b,label){
  if(JSON.stringify(a)===JSON.stringify(r)&&JSON.stringify(b)===JSON.stringify(sites))throw Error("Batch100 ineffective mutation: "+label);
  let failed=false;try{verifyArmAppTextureLayersMultiUnitSamplerArchive(a,prior,priorSites,b)}catch(e){failed=true;}if(!failed)throw Error("Batch100 archive mutation accepted: "+label);rejected++;
 }
 function walk(x,path,kind){
  if(x!==null&&typeof x==="object"){for(const k of Object.keys(x))walk(x[k],[...path,k],kind);return;}
  const a=kind===0?clone(r):r,b=kind===1?clone(sites):sites,root=kind===0?a:b,parent=path.slice(0,-1).reduce((v,k)=>v[k],root),key=path[path.length-1];
  parent[key]=typeof x==="boolean"?!x:typeof x==="number"?x+1:x===null?1:x+"-mutated";reject(a,b,kind+":"+path.join("."));
 }
 walk(r,[],0);walk(sites,[],1);
 for(const [i,mutate] of [a=>{a.nativeArm64Verified=true;a.nativeArmGuestBootVerified=true;},a=>{a.arrayMipmappingVerified=true;a.arrayFilteringVerified=true;},a=>{a.batch93ExactAcceptanceRemainsFalse=false;a.nativeLayerAttachmentSwitchingVerified=true;},a=>{a.application.native.read2Hash=a.application.native.read0Hash;a.application.native.read3Hash=a.application.native.read1Hash;},a=>{a.application.native.swapChangedBytes=0;a.application.native.swapUnchangedBytes=512;},a=>{a.application.native.otherUnitBytesIdentical=127;},a=>{a.application.native.rawPixelBytes=[255];},a=>{a.application.native.read4Hash=a.application.native.read2Hash;},a=>{a.arbitraryMultiUnitSamplerBehaviorVerified=true;},a=>{a.application.native.unit0BindingChanges=4;a.application.native.unit1BindingChanges=4;},a=>{a.application.native.samplerObjectsDeleted=1;a.application.native.glObjectsDeleted=8;},a=>{a.application.native.read5Hash=a.application.native.read4Hash;a.application.native.returnBytesIdentical=512;},a=>{a.application.native.isolatedUnitChangedBytes=224;a.application.native.otherUnitBytesIdentical=0;},a=>{a.application.native.unitBindingChecks=7;a.application.native.dualUnitDraws=7;}].entries()){const x=clone(r);mutate(x.aggregate);reject(x,sites,"aggregate "+i);}
 for(const [i,mutate] of [s=>s.layerModeSequence[1]=[1,1],s=>s.modeSamplerBindings[2]=[0,2],s=>s.coordinateOffsetPixels=.5,s=>s.checks[16].expression=s.checks[16].expression.replace("desired[u]","desired[0]"),s=>s.checks[17].expression=s.checks[17].expression.replace("unit1==1","unit1==0"),s=>s.checks[48].expression="isolated==shouldChange",s=>s.checks[49].expression="images[2][i]==images[2][i]",s=>{[s.hashes[0],s.hashes[1]]=[s.hashes[1],s.hashes[0]];},s=>s.checks.pop()].entries()){const x=clone(sites);mutate(x);reject(r,x,"sites "+i);}
 return rejected;
}

const armAppTextureLayersMultiUnitSamplerRecord=JSON.parse(readFileSync(new URL("./evidence/47710252656.json",import.meta.url),"utf8"));
const armAppTextureLayersMultiUnitSamplerSites=JSON.parse(readFileSync(new URL("./evidence/batch100-diagnostic-sites.json",import.meta.url),"utf8"));
const armAppTextureLayersMultiUnitSamplerArchive=verifyArmAppTextureLayersMultiUnitSamplerArchive(armAppTextureLayersMultiUnitSamplerRecord,armAppTextureLayersSamplerOverrideRecord,armAppTextureLayersSamplerOverrideSites,armAppTextureLayersMultiUnitSamplerSites);
const armAppTextureLayersMultiUnitSamplerNegatives=checkArmAppTextureLayersMultiUnitSamplerArchiveNegatives(armAppTextureLayersMultiUnitSamplerRecord,armAppTextureLayersSamplerOverrideRecord,armAppTextureLayersSamplerOverrideSites,armAppTextureLayersMultiUnitSamplerSites);

const batch101SourceChecks=[1,2,3,4,5,6,7,8,9,10,11,12,13,14,"get_int(GL_ACTIVE_TEXTURE)==(GLint)(GL_TEXTURE0+u)&&(GLuint)get_int(GL_TEXTURE_BINDING_2D_ARRAY)==source&&get_int(GL_TEXTURE_BINDING_2D)==0&&(GLuint)get_int(GL_SAMPLER_BINDING)==samplers[u]&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER)==GL_NEAREST&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER)==GL_NEAREST&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_S)==GL_CLAMP_TO_EDGE&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_T)==GL_CLAMP_TO_EDGE&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_BASE_LEVEL)==0&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAX_LEVEL)==0","(restore==0&&s->v[F_PATCH_UPLOADS]==0)||(restore==1&&s->v[F_PATCH_UPLOADS]==1)","get_int(GL_ACTIVE_TEXTURE)==(GLint)(GL_TEXTURE0+unit)&&(GLuint)get_int(GL_TEXTURE_BINDING_2D_ARRAY)==source&&(GLuint)get_int(GL_SAMPLER_BINDING)==samplers[unit]",38,"phase>=0&&phase<=1&&layer>=0&&layer<LAYERS&&epoch==2*phase+layer&&phase==(s->v[F_PATCH_UPLOADS]==1)",18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,41,42,43,44,45,46,"images[0][i]==images[5][i]&&images[1][i]==images[6][i]",50,"a==nearest&&b==linear","!a","!a","!b","!b","s.v[F_TOTAL_BYTE_COMPARISONS]==1792&&s.v[F_LAYER_UPLOADS]==2&&s.v[F_UPLOADED_BYTES]==584&&s.v[F_PATCH_UPLOADS]==2&&s.v[F_PATCH_UPLOADED_BYTES]==72&&s.v[F_PATCH_UPDATE_CALLS]==1&&s.v[F_PATCH_RESTORE_CALLS]==1&&s.v[F_PATCH_BOUND_UNIT_CHECKS]==8&&s.v[F_SAMPLER_OBJECTS_CREATED]==2&&s.v[F_SAMPLER_PARAMETER_CHECKS]==16&&s.v[F_SAMPLER_BINDING_CHANGES]==2&&s.v[F_UNIT0_BINDING_CHANGES]==1&&s.v[F_UNIT1_BINDING_CHANGES]==1&&s.v[F_DUAL_UNIT_DRAWS]==7&&s.v[F_UNIT_BINDING_CHECKS]==22&&s.v[F_NEAREST_PATCH_CHANGED_BYTES]==18&&s.v[F_LINEAR_PATCH_CHANGED_BYTES]==32&&s.v[F_PATCH_OUTSIDE_BYTES_IDENTICAL]==206&&s.v[F_OTHER_LAYER_BYTES_IDENTICAL]==256&&s.v[F_RETURN_BYTES_IDENTICAL]==512&&s.v[F_UPDATED_REPEAT_BYTES_IDENTICAL]==256&&s.v[F_SAMPLER_DRAWS]==7&&s.v[F_SAMPLER_READBACKS]==7&&eglGetCurrentContext()==ctx",52,53,54,55,56,57,58,59,60,61,62];

function verifyArmAppTextureLayersBoundSubimageArchive(r,prior,priorSites,sites){
 const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP BOUND SUBIMAGE: "+msg)};
 const clone=x=>JSON.parse(JSON.stringify(x)),canon=x=>x===null||typeof x!=="object"?x:Array.isArray(x)?x.map(canon):Object.fromEntries(Object.keys(x).sort().map(k=>[k,canon(x[k])]));
 const equal=(a,b,msg)=>assert(JSON.stringify(canon(a))===JSON.stringify(canon(b)),msg);
 assert(prior.run===47710252656&&prior.aggregate.arrayMultiUnitSamplerIsolationVerified===true&&prior.aggregate.batch93ExactAcceptanceRemainsFalse===true&&prior.aggregate.nativeArm64Verified===false,"prior narrow acceptance unchanged");
 const expected=clone(prior),a=expected.aggregate,run=47712372870,sourceRevision="56e918e55b46a1654e9bc87a1a0592bb20094ab9";
 Object.assign(expected,{run,job:146280797753,sourceRevision});
 delete a.translatedArm64MultiUnitSamplerIsolationVerified;delete a.arrayMultiUnitSamplerIsolationVerified;
 Object.assign(a,{run:String(run),sourceRevision,evidenceKind:"owned_single_x86_64_app_translated_arm64_texture_layers_bound_subimage",translatedArm64BoundSubimageSamplingVerified:true,arrayBoundSubimageSamplingRestorationVerified:true,batch100MultiUnitSamplerAcceptanceUnchanged:true,outcome:"arm64_app_native_array_bound_subimage_sampling_restoration_via_translation_verified"});
 Object.assign(a.packageIdentity,{librarySha256:"be5f89ab0a880682a9bdea5bc6da9077c2fee554b35d07869ef03e000743eb22",apkSha256:"99ca5717030df5665c9d9ce5b67207ce535e1769b8781b19130e5055cdd7e73f"});
 const side=8,layers=2,levels=1,coordinateOffsetPixels=.25,patchBox=[2,2,0,3,3,1],patchDelta=[32,48,16,0],patchActiveUnits=[1,0],fixedSamplerBindings=[1,2],layerPhaseSequence=[[0,0],[1,0],[0,1],[1,1],[0,1],[0,0],[1,0]];
 const clamp=i=>Math.max(0,Math.min(side-1,i));
 const inBox=(x,y)=>x>=patchBox[0]&&x<patchBox[0]+patchBox[3]&&y>=patchBox[1]&&y<patchBox[1]+patchBox[4];
 const texel=(l,x,y,phase)=>{x=clamp(x);y=clamp(y);const base=[16+112*l+4*x,32+112*l+4*y,48+128*l+4*x+4*y,255];return phase&&l===patchBox[2]&&inBox(x,y)?base.map((v,k)=>v+patchDelta[k]):base;};
 const sample=(l,x,y,phase,linear)=>{const sx=x+coordinateOffsetPixels,sy=y+coordinateOffsetPixels,ix=Math.floor(sx),iy=Math.floor(sy),tx=sx-ix,ty=sy-iy;if(!linear)return texel(l,Math.floor(sx+.5),Math.floor(sy+.5),phase);const q=(u,v)=>texel(l,u,v,phase);return [0,1,2,3].map(k=>(1-ty)*((1-tx)*q(ix,iy)[k]+tx*q(ix+1,iy)[k])+ty*((1-tx)*q(ix,iy+1)[k]+tx*q(ix+1,iy+1)[k]));};
 const pixels=layerPhaseSequence.map(([l,phase])=>Array.from({length:side*side},(_,i)=>{const x=i%side,y=Math.floor(i/side),u=sample(l,x,y,phase,false),v=sample(1-l,x,y,phase,true);return [u[0],u[1],v[0],v[1]];}).flat());
 assert(pixels.every(p=>p.every(v=>Number.isInteger(v)&&v>=0&&v<=255)),"integer byte oracle");
 const hashes=pixels.map(p=>p.reduce((h,b)=>Math.imul(h^b,16777619)>>>0,2166136261)),changed=(p,q)=>p.reduce((n,v,i)=>n+Number(v!==q[i]),0);
 const nearestPatchChangedBytes=changed(pixels[0],pixels[2]),linearPatchChangedBytes=changed(pixels[1],pixels[3]);
 let patchOutsideBytesIdentical=0,otherLayerBytesIdentical=0;
 for(const [before,after,nearest] of [[0,2,true],[1,3,false]])for(let i=0;i<pixels[before].length;i++){const x=Math.floor(i/4)%side,y=Math.floor(i/(4*side)),target=nearest?i%4<2:i%4>=2,covered=nearest?inBox(x,y):[0,1].some(dx=>[0,1].some(dy=>inBox(x+dx,y+dy)));const different=pixels[before][i]!==pixels[after][i];assert(different===(target&&covered),"exact channel and spatial change mask");if(!target&&!different)otherLayerBytesIdentical++;else if(target&&!covered&&!different)patchOutsideBytesIdentical++;}
 const returnBytesIdentical=pixels[0].length+pixels[1].length-changed(pixels[0],pixels[5])-changed(pixels[1],pixels[6]),updatedRepeatBytesIdentical=pixels[2].length-changed(pixels[2],pixels[4]);
 const patchUploadedBytes=2*patchBox[3]*patchBox[4]*patchBox[5]*4,uploadedBytes=side*side*layers*4+patchUploadedBytes,totalByteComparisons=pixels.reduce((n,v)=>n+v.length,0),dualUnitDraws=pixels.length,patchBoundUnitChecks=2*2*patchActiveUnits.length,unitBindingChecks=2*dualUnitDraws+patchBoundUnitChecks,samplerParameterChecks=2*(1+dualUnitDraws);
 assert(new Set(hashes).size===4&&nearestPatchChangedBytes===18&&linearPatchChangedBytes===32&&otherLayerBytesIdentical===256&&patchOutsideBytesIdentical===206&&returnBytesIdentical===512&&updatedRepeatBytesIdentical===256,"patch/restoration and preserved bytes");
 const native=a.application.native;
 for(const k of ["oneUnitUnboundDraws","bothUnitsBoundDraws","swapChangedBytes","swapUnchangedBytes","isolatedUnitChangedBytes","otherUnitBytesIdentical"])delete native[k];
 Object.assign(native,{uploadedBytes,patchUploads:2,patchUploadedBytes,patchUpdateCalls:1,patchRestoreCalls:1,patchBoundUnitChecks,samplerBindingChanges:2,unit0BindingChanges:1,unit1BindingChanges:1,dualUnitDraws,unitBindingChecks,samplerParameterChecks,returnBytesIdentical,updatedRepeatBytesIdentical,nearestPatchChangedBytes,linearPatchChangedBytes,patchOutsideBytesIdentical,otherLayerBytesIdentical,totalByteComparisons});
 pixels.forEach((p,i)=>{native["read"+i+"Matches"]=p.length;native["read"+i+"Hash"]=hashes[i];});
 expected.oracleSelfTest.negativeControlsRejected=261;
 for(const k of ["layerAndUnitSamplerSequenceRequired","independentDualUnitSamplerOracleVerified","sameTextureDistinctSamplerObjectsRequired","observedIsolatedUnitAndReturnAgreementRequired"])delete expected.oracleSelfTest[k];
 Object.assign(expected.oracleSelfTest,{layerAndPatchPhaseSequenceRequired:true,independentBoundSubimageOracleVerified:true,fixedDualUnitBindingsAcrossUploadsRequired:true,observedPatchFootprintAndRestorationRequired:true});
 equal(r,expected,"complete aggregate and independent patch pixel oracle");
 const checks=batch101SourceChecks.map((v,i)=>({id:i+1,expression:typeof v==="number"?priorSites.checks[v-1].expression:v}));
 equal(sites,{schema:1,description:"Batch101 partial array subimage update and restoration while two fixed texture units remain bound; nearest and linear footprint",checks,nativeCheckpointOffset:3,expectedTraceLength:28,side,layers,levels,layerPhaseSequence,fixedSamplerBindings,patchBox,patchDelta,patchActiveUnits,coordinateOffsetPixels,uploadedBytes,patchUploadedBytes,nearestPatchChangedBytes,linearPatchChangedBytes,patchOutsideBytesIdentical,otherLayerBytesIdentical,returnBytesIdentical,updatedRepeatBytesIdentical,hashes},"complete normalized source map");
 assert(checks.length===67&&Object.keys(native).length===76,"exact report and source schema");
 return {archivedRecordsChecked:1,run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,levels:[8],layers,layerPhaseSequence,fixedSamplerBindings,patchBox,patchDelta,patchActiveUnits,coordinateOffsetPixels,uploadedBytes,patchUploadedBytes,readbacks:7,totalByteComparisons,expectedBytesMatched:totalByteComparisons,hashes,dualUnitDraws,unitBindingChecks,patchBoundUnitChecks,samplerParameterChecks,nearestPatchChangedBytes,linearPatchChangedBytes,patchOutsideBytesIdentical,otherLayerBytesIdentical,returnBytesIdentical,updatedRepeatBytesIdentical,events:28,checkpointCount:32,arrayBoundSubimageSamplingRestorationVerified:true,fullRgbaCoverageVerified:false,generalSelectiveLayerUpdateVerified:false,generalArrayFilteringVerified:false,nativeArm64RuntimeVerified:false,directArrayFboRepairVerified:false,gameTextureLayerPathTested:false,sharedGameplayVerified:false,batch93ExactAcceptanceRemainsFalse:true,batch100MultiUnitSamplerAcceptanceUnchanged:true,freshExecution:false};
}

function checkArmAppTextureLayersBoundSubimageArchiveNegatives(r,prior,priorSites,sites){
 const clone=x=>JSON.parse(JSON.stringify(x));let rejected=0;
 function reject(a,b,label){if(JSON.stringify(a)===JSON.stringify(r)&&JSON.stringify(b)===JSON.stringify(sites))throw Error("Batch101 ineffective mutation: "+label);let failed=false;try{verifyArmAppTextureLayersBoundSubimageArchive(a,prior,priorSites,b)}catch(e){failed=true;}if(!failed)throw Error("Batch101 archive mutation accepted: "+label);rejected++;}
 function walk(x,path,kind){if(x!==null&&typeof x==="object"){for(const k of Object.keys(x))walk(x[k],[...path,k],kind);return;}const a=kind===0?clone(r):r,b=kind===1?clone(sites):sites,root=kind===0?a:b,parent=path.slice(0,-1).reduce((v,k)=>v[k],root),key=path[path.length-1];parent[key]=typeof x==="boolean"?!x:typeof x==="number"?x+1:x===null?1:x+"-mutated";reject(a,b,kind+":"+path.join("."));}
 walk(r,[],0);walk(sites,[],1);
 for(const [i,mutate] of [a=>{a.nativeArm64Verified=true;a.nativeArmGuestBootVerified=true;},a=>{a.nativeSelectiveLayerUpdateVerified=true;a.nativeLayerAttachmentSwitchingVerified=true;},a=>{a.batch93ExactAcceptanceRemainsFalse=false;a.batch100MultiUnitSamplerAcceptanceUnchanged=false;},a=>{a.application.native.read2Hash=a.application.native.read0Hash;a.application.native.read3Hash=a.application.native.read1Hash;},a=>{a.application.native.read5Hash=a.application.native.read2Hash;a.application.native.read6Hash=a.application.native.read3Hash;},a=>{a.application.native.nearestPatchChangedBytes=0;a.application.native.linearPatchChangedBytes=0;},a=>{a.application.native.otherLayerBytesIdentical=255;},a=>{a.fullRgbaCoverageVerified=true;},a=>{a.application.native.patchBoundUnitChecks=4;a.application.native.unitBindingChecks=18;},a=>{a.application.native.samplerBindingChanges=4;a.application.native.unit0BindingChanges=2;a.application.native.unit1BindingChanges=2;},a=>{a.application.native.patchUploadedBytes=36;a.application.native.uploadedBytes=548;},a=>{a.application.native.rawPixelBytes=[255];}].entries()){const x=clone(r);mutate(x.aggregate);reject(x,sites,"aggregate "+i);}
 for(const [i,mutate] of [s=>s.layerPhaseSequence[5]=[0,1],s=>s.patchBox[2]=1,s=>s.patchDelta[0]=0,s=>s.patchActiveUnits.reverse(),s=>s.fixedSamplerBindings.reverse(),s=>s.coordinateOffsetPixels=.5,s=>s.checks[14].expression=s.checks[14].expression.replace("samplers[u]","samplers[0]"),s=>s.checks[48].expression="images[0][i]==images[0][i]",s=>s.checks.pop()].entries()){const x=clone(sites);mutate(x);reject(r,x,"sites "+i);}
 return rejected;
}

const armAppTextureLayersBoundSubimageRecord=JSON.parse(readFileSync(new URL("./evidence/47712372870.json",import.meta.url),"utf8"));
const armAppTextureLayersBoundSubimageSites=JSON.parse(readFileSync(new URL("./evidence/batch101-diagnostic-sites.json",import.meta.url),"utf8"));
const armAppTextureLayersBoundSubimageArchive=verifyArmAppTextureLayersBoundSubimageArchive(armAppTextureLayersBoundSubimageRecord,armAppTextureLayersMultiUnitSamplerRecord,armAppTextureLayersMultiUnitSamplerSites,armAppTextureLayersBoundSubimageSites);
const armAppTextureLayersBoundSubimageNegatives=checkArmAppTextureLayersBoundSubimageArchiveNegatives(armAppTextureLayersBoundSubimageRecord,armAppTextureLayersMultiUnitSamplerRecord,armAppTextureLayersMultiUnitSamplerSites,armAppTextureLayersBoundSubimageSites);

function verifyArmAppTextureLayersBaSubimageFailureArchive(r,prior,priorSites,sites){
 const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP B/A SUBIMAGE FAILURE: "+msg)},clone=x=>JSON.parse(JSON.stringify(x)),canon=x=>x===null||typeof x!=="object"?x:Array.isArray(x)?x.map(canon):Object.fromEntries(Object.keys(x).sort().map(k=>[k,canon(x[k])])),equal=(a,b,msg)=>assert(JSON.stringify(canon(a))===JSON.stringify(canon(b)),msg);
 assert(prior.run===47712372870&&prior.aggregate.arrayBoundSubimageSamplingRestorationVerified===true&&prior.aggregate.nativeArm64Verified===false&&prior.aggregate.batch93ExactAcceptanceRemainsFalse===true,"prior narrow acceptance unchanged");
 const expected=clone(prior),a=expected.aggregate,run=47715465185,sourceRevision="280daf9fd7da4dce6aa71de94ce1a0c9c39ebe8c";
 Object.assign(expected,{run,job:146290588266,sourceRevision});
 delete a.translatedArm64BoundSubimageSamplingVerified;delete a.arrayBoundSubimageSamplingRestorationVerified;
 Object.assign(a,{run:String(run),sourceRevision,evidenceKind:"owned_single_x86_64_app_translated_arm64_texture_layers_ba_subimage",nativeEs3PbufferContextVerified:false,nativeArrayLayerStorageVerified:false,nativeArraySamplerPixelsVerified:false,nativeTextureLayerRetirementVerified:false,probeCompleted:false,translatedArm64BaSubimageSamplingVerified:false,arrayBaSubimageSamplingRestorationVerified:false,batch101BoundSubimageAcceptanceUnchanged:true,instrumentationResultCode:0,failureStage:"native_texture_layers_instrumentation",outcome:"native_texture_layers_oracle_failed"});
 Object.assign(a.packageIdentity,{librarySha256:"53bc8be3bbba99d93427c559adc03dae4cb6778e94dd8f509a29c1d8f6e59e33",apkSha256:"8d48f2877324f4826a5e36f90a0d6cb2f63807015ceb7382ea2e855104841ad1"});
 a.instrumentationStatus.completionCodeCategory="canceled";a.application.outcome="incomplete";
 const side=8,alphaBase=[64,48,4,8],patchDelta=[0,0,32,48],observedSourceChannels=[2,3],layerPhaseSequence=[[0,0],[1,0],[0,1],[1,1],[0,1],[0,0],[1,0]];
 const texel=(l,x,y,phase)=>{const base=[16+112*l+4*x,32+112*l+4*y,48+128*l+4*x+4*y,alphaBase[0]+alphaBase[1]*l+alphaBase[2]*x+alphaBase[3]*y];return phase&&l===0&&x>=2&&x<5&&y>=2&&y<5?base.map((v,k)=>v+patchDelta[k]):base;};
 const pixels=layerPhaseSequence.map(([layer,phase])=>Array.from({length:64},(_,i)=>{const x=i%side,y=Math.floor(i/side),u=texel(layer,x,y,phase),q=(x,y)=>texel(1-layer,Math.min(x,7),Math.min(y,7),phase),p=q(x,y),v=q(x+1,y),w=q(x,y+1),z=q(x+1,y+1);return [...u.slice(2),...[2,3].map(k=>(9*p[k]+3*v[k]+3*w[k]+z[k])/16)];}).flat());
 assert(pixels.every(p=>p.every(v=>Number.isInteger(v)&&v>=0&&v<=255)),"integer byte oracle");
 const hashes=pixels.map(p=>p.reduce((h,v)=>Math.imul(h^v,16777619)>>>0,2166136261)),changed=(p,q)=>p.filter((v,i)=>v!==q[i]).length,perChannel=(p,q)=>[0,1,2,3].map(k=>p.filter((v,i)=>i%4===k&&v!==q[i]).length),nearestChangedOutputChannels=perChannel(pixels[0],pixels[2]),linearChangedOutputChannels=perChannel(pixels[1],pixels[3]);
 let otherLayerBytesIdentical=0,patchOutsideBytesIdentical=0;
 for(const [before,after,nearest] of [[0,2,true],[1,3,false]])for(let i=0;i<256;i++){const x=Math.floor(i/4)%8,y=Math.floor(i/32),target=nearest?i%4<2:i%4>=2,covered=nearest?x>=2&&x<5&&y>=2&&y<5:x>=1&&x<5&&y>=1&&y<5;const different=pixels[before][i]!==pixels[after][i];assert(different===(target&&covered),"exact per-channel spatial mask");if(!target)otherLayerBytesIdentical++;else if(!covered)patchOutsideBytesIdentical++;}
 const returnBytesIdentical=512-changed(pixels[0],pixels[5])-changed(pixels[1],pixels[6]),updatedRepeatBytesIdentical=256-changed(pixels[2],pixels[4]),totalByteComparisons=pixels.reduce((n,p)=>n+p.length,0),nearestPatchChangedBytes=changed(pixels[0],pixels[2]),linearPatchChangedBytes=changed(pixels[1],pixels[3]);
 assert(hashes.every((h,i)=>h!==prior.aggregate.application.native["read"+i+"Hash"])&&new Set(hashes).size===4&&returnBytesIdentical===512&&updatedRepeatBytesIdentical===256&&otherLayerBytesIdentical===256&&patchOutsideBytesIdentical===206&&nearestPatchChangedBytes===18&&linearPatchChangedBytes===32,"exact B/A readback, distinct from stale R/G constants");
 equal(nearestChangedOutputChannels,[9,9,0,0],"nearest channel counts");equal(linearChangedOutputChannels,[0,0,16,16],"linear channel counts");
 Object.assign(a.application.native,{returnBytesIdentical,updatedRepeatBytesIdentical,totalByteComparisons,nearestPatchChangedBytes,linearPatchChangedBytes,otherLayerBytesIdentical,patchOutsideBytesIdentical});pixels.forEach((p,i)=>{a.application.native["read"+i+"Matches"]=p.length;a.application.native["read"+i+"Hash"]=hashes[i];});
 delete expected.oracleSelfTest.independentBoundSubimageOracleVerified;Object.assign(expected.oracleSelfTest,{negativeControlsRejected:268,independentBaSubimageOracleVerified:true,variableAlphaAndBothObservedChannelsRequired:true});
 equal(r,expected,"complete canceled report; native counters are not full application acceptance");
 equal(sites,{...clone(priorSites),description:"Batch102 partial array B/A subimage update and restoration with variable alpha while two fixed texture units remain bound; nearest and linear footprint",patchDelta,hashes,observedSourceChannels,alphaBase,nearestChangedOutputChannels,linearChangedOutputChannels},"source map derived from Batch101");
 return {archivedRecordsChecked:1,run,nativeReportedBytesMatched:totalByteComparisons,hashes,nearestChangedOutputChannels,linearChangedOutputChannels,otherLayerBytesIdentical,patchOutsideBytesIdentical,returnBytesIdentical,updatedRepeatBytesIdentical,nativePhasesReported:28,instrumentationResultCode:0,applicationOutcome:"incomplete",arrayBaSubimageSamplingRestorationVerified:false,probeCompleted:false,batch101BoundSubimageAcceptanceUnchanged:true,nativeArm64RuntimeVerified:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppTextureLayersBaSubimageFailureArchiveNegatives(r,prior,priorSites,sites){
 const clone=x=>JSON.parse(JSON.stringify(x));let rejected=0;
 function reject(a,b,label){if(JSON.stringify(a)===JSON.stringify(r)&&JSON.stringify(b)===JSON.stringify(sites))throw Error("Batch102 ineffective archive mutation: "+label);let failed=false;try{verifyArmAppTextureLayersBaSubimageFailureArchive(a,prior,priorSites,b)}catch(e){failed=true;}if(!failed)throw Error("Batch102 failure archive mutation accepted: "+label);rejected++;}
 function walk(x,path,kind){if(x!==null&&typeof x==="object"){for(const k of Object.keys(x))walk(x[k],[...path,k],kind);return;}const a=kind===0?clone(r):r,b=kind===1?clone(sites):sites,root=kind===0?a:b,parent=path.slice(0,-1).reduce((v,k)=>v[k],root),key=path[path.length-1];parent[key]=typeof x==="boolean"?!x:typeof x==="number"?x+1:x===null?1:x+"-mutated";reject(a,b,kind+":"+path.join("."));}
 walk(r,[],0);walk(sites,[],1);
 for(const [i,mutate] of [a=>{a.probeCompleted=true;a.application.outcome="pass";a.instrumentationResultCode=-1;},a=>{a.arrayBaSubimageSamplingRestorationVerified=true;a.translatedArm64BaSubimageSamplingVerified=true;},a=>{a.nativeArraySamplerPixelsVerified=true;a.nativeTextureLayerRetirementVerified=true;},a=>{delete a.failureStage;},a=>{a.application.native.read0Hash=399059433;},a=>{a.nativeArm64Verified=true;a.sharedGameplayVerified=true;},a=>{a.batch101BoundSubimageAcceptanceUnchanged=false;},a=>{a.application.native.rawPixelBytes=[1];}].entries()){const x=clone(r);mutate(x.aggregate);reject(x,sites,"aggregate "+i);}
 for(const [i,mutate] of [s=>s.observedSourceChannels=[0,1],s=>s.alphaBase=[255,0,0,0],s=>s.patchDelta=[32,48,16,0],s=>s.nearestChangedOutputChannels=[18,0,0,0],s=>s.linearChangedOutputChannels=[0,0,32,0],s=>s.checks.pop()].entries()){const x=clone(sites);mutate(x);reject(r,x,"sites "+i);}
 return rejected;
}

const armAppTextureLayersBaSubimageFailureRecord=JSON.parse(readFileSync(new URL("./evidence/47715465185.json",import.meta.url),"utf8"));
const armAppTextureLayersBaSubimageFailureSites=JSON.parse(readFileSync(new URL("./evidence/batch102-diagnostic-sites.json",import.meta.url),"utf8"));
const armAppTextureLayersBaSubimageFailureArchive=verifyArmAppTextureLayersBaSubimageFailureArchive(armAppTextureLayersBaSubimageFailureRecord,armAppTextureLayersBoundSubimageRecord,armAppTextureLayersBoundSubimageSites,armAppTextureLayersBaSubimageFailureSites);
const armAppTextureLayersBaSubimageFailureNegatives=checkArmAppTextureLayersBaSubimageFailureArchiveNegatives(armAppTextureLayersBaSubimageFailureRecord,armAppTextureLayersBoundSubimageRecord,armAppTextureLayersBoundSubimageSites,armAppTextureLayersBaSubimageFailureSites);

function verifyArmAppTextureLayersBaSubimageArchive(r,failure,sites){
 const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP B/A SUBIMAGE: "+msg)},clone=x=>JSON.parse(JSON.stringify(x)),canon=x=>x===null||typeof x!=="object"?x:Array.isArray(x)?x.map(canon):Object.fromEntries(Object.keys(x).sort().map(k=>[k,canon(x[k])])),equal=(a,b,msg)=>assert(JSON.stringify(canon(a))===JSON.stringify(canon(b)),msg);
 const f=failure.aggregate;
 assert(failure.run===47715465185&&f.application.outcome==="incomplete"&&f.instrumentationResultCode===0&&f.probeCompleted===false&&f.arrayBaSubimageSamplingRestorationVerified===false&&f.batch101BoundSubimageAcceptanceUnchanged===true,"historical canceled evidence retained");
 const expected=clone(failure),a=expected.aggregate,run=47716345414,sourceRevision="33a0f5817e792816afc2aaa2607481694c71299e";
 Object.assign(expected,{run,job:146293386017,sourceRevision});
 Object.assign(a,{run:String(run),sourceRevision,nativeEs3PbufferContextVerified:true,nativeArrayLayerStorageVerified:true,nativeArraySamplerPixelsVerified:true,nativeTextureLayerRetirementVerified:true,probeCompleted:true,translatedArm64BaSubimageSamplingVerified:true,arrayBaSubimageSamplingRestorationVerified:true,instrumentationResultCode:-1,outcome:"arm64_app_native_array_ba_subimage_sampling_restoration_via_translation_verified"});
 delete a.failureStage;a.publicSdkInventory.availableGiBAtStart=87;a.packageIdentity.apkSha256="77ff22a3d47374edb199e481569698f936d595db1cfd67840436649a46b8b202";a.instrumentationStatus.completionCodeCategory="success";a.application.outcome="pass";
 Object.assign(expected.oracleSelfTest,{negativeControlsRejected:273,javaPythonExpectedFieldsAndValuesRequired:true});
 // Reconstruct the two source channels and bilinear result without reading driver pixels.
 const side=8,delta=[0,0,32,48],alphaBase=[64,48,4,8],sequence=[[0,0],[1,0],[0,1],[1,1],[0,1],[0,0],[1,0]],clamp=v=>Math.min(7,Math.max(0,v)),patch=(x,y)=>x>=2&&x<5&&y>=2&&y<5;
 function texel(l,x,y,phase){x=clamp(x);y=clamp(y);let b=48+128*l+4*x+4*y,alpha=64+48*l+4*x+8*y;if(l===0&&phase&&patch(x,y)){b+=32;alpha+=48;}return [b,alpha];}
 const pixels=sequence.map(([layer,phase])=>Array.from({length:64},(_,i)=>{const x=i%8,y=Math.floor(i/8),n=texel(layer,x,y,phase),s=(dx,dy)=>texel(1-layer,x+dx,y+dy,phase),p=s(0,0),q=s(1,0),u=s(0,1),v=s(1,1);return [...n,...[0,1].map(k=>(9*p[k]+3*q[k]+3*u[k]+v[k])/16)];}).flat());
 assert(pixels.every(p=>p.every(v=>Number.isInteger(v)&&v>=0&&v<=255)),"integer byte oracle");
 const hashes=pixels.map(p=>p.reduce((h,b)=>Math.imul(h^b,16777619)>>>0,2166136261)),changed=(a,b)=>a.filter((v,i)=>v!==b[i]).length,channel=(a,b)=>[0,1,2,3].map(k=>a.filter((v,i)=>i%4===k&&v!==b[i]).length),nearestChangedOutputChannels=channel(pixels[0],pixels[2]),linearChangedOutputChannels=channel(pixels[1],pixels[3]);
 let otherLayerBytesIdentical=0,patchOutsideBytesIdentical=0;
 for(const [before,after,nearest] of [[0,2,true],[1,3,false]])for(let i=0;i<256;i++){const x=Math.floor(i/4)%8,y=Math.floor(i/32),target=nearest?i%4<2:i%4>=2,covered=nearest?patch(x,y):[0,1].some(dx=>[0,1].some(dy=>patch(x+dx,y+dy))),different=pixels[before][i]!==pixels[after][i];assert(different===(target&&covered),"exact spatial mask");if(!target&&!different)otherLayerBytesIdentical++;else if(target&&!covered&&!different)patchOutsideBytesIdentical++;}
 const returnBytesIdentical=512-changed(pixels[0],pixels[5])-changed(pixels[1],pixels[6]),updatedRepeatBytesIdentical=256-changed(pixels[2],pixels[4]),totalByteComparisons=pixels.reduce((n,p)=>n+p.length,0),nearestPatchChangedBytes=changed(pixels[0],pixels[2]),linearPatchChangedBytes=changed(pixels[1],pixels[3]);
 assert(new Set(hashes).size===4&&nearestPatchChangedBytes===18&&linearPatchChangedBytes===32&&otherLayerBytesIdentical===256&&patchOutsideBytesIdentical===206&&returnBytesIdentical===512&&updatedRepeatBytesIdentical===256,"patch and restoration");
 equal(nearestChangedOutputChannels,[9,9,0,0],"nearest channels");equal(linearChangedOutputChannels,[0,0,16,16],"linear channels");
 equal(sites.layerPhaseSequence,sequence,"source sequence");equal(sites.patchDelta,delta,"source delta");equal(sites.alphaBase,alphaBase,"variable alpha");equal(sites.observedSourceChannels,[2,3],"observed source channels");equal(sites.hashes,hashes,"source hashes");equal(sites.nearestChangedOutputChannels,nearestChangedOutputChannels,"source nearest counts");equal(sites.linearChangedOutputChannels,linearChangedOutputChannels,"source linear counts");
 const n=a.application.native;
 for(const [k,v] of Object.entries({returnBytesIdentical,updatedRepeatBytesIdentical,totalByteComparisons,nearestPatchChangedBytes,linearPatchChangedBytes,otherLayerBytesIdentical,patchOutsideBytesIdentical}))assert(n[k]===v,"independent counter "+k);
 pixels.forEach((p,i)=>assert(n["read"+i+"Matches"]===p.length&&n["read"+i+"Hash"]===hashes[i],"independent read "+i));
 equal(r,expected,"exact completed report after Java table correction, same native counters and JNI identity");
 assert(r.aggregate.packageIdentity.librarySha256===f.packageIdentity.librarySha256&&r.aggregate.packageIdentity.apkSha256!==f.packageIdentity.apkSha256,"unchanged native binary, distinct corrected APK");
 return {archivedRecordsChecked:1,run,priorCanceledRun:failure.run,guestPrimaryAbi:"x86_64",guestKernel:"x86_64",libraryElfMachine:183,installedArm64AbiSelected:true,unchangedNativeLibrarySha256:true,sameNativeCountersAsCanceledRun:true,readbacks:7,totalByteComparisons,expectedBytesMatched:totalByteComparisons,hashes,observedSourceChannels:[2,3],nearestChangedOutputChannels,linearChangedOutputChannels,nearestPatchChangedBytes,linearPatchChangedBytes,otherLayerBytesIdentical,patchOutsideBytesIdentical,returnBytesIdentical,updatedRepeatBytesIdentical,unitBindingChecks:22,samplerParameterChecks:16,events:28,checkpointCount:32,instrumentationResultCode:-1,arrayBaSubimageSamplingRestorationVerified:true,batch101BoundSubimageAcceptanceUnchanged:true,fullSimultaneousRgbaCoverageVerified:false,generalSelectiveLayerUpdateVerified:false,directArrayFboRepairVerified:false,nativeArm64RuntimeVerified:false,physicalGpuVerified:false,gameTextureLayerPathTested:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppTextureLayersBaSubimageArchiveNegatives(r,failure,sites){
 const clone=x=>JSON.parse(JSON.stringify(x));let rejected=0;
 function reject(a,b,label){if(JSON.stringify(a)===JSON.stringify(r)&&JSON.stringify(b)===JSON.stringify(sites))throw Error("Batch102 success ineffective mutation: "+label);let failed=false;try{verifyArmAppTextureLayersBaSubimageArchive(a,failure,b)}catch(e){failed=true;}if(!failed)throw Error("Batch102 success archive mutation accepted: "+label);rejected++;}
 function walk(x,path){if(x!==null&&typeof x==="object"){for(const k of Object.keys(x))walk(x[k],[...path,k]);return;}const a=clone(r),parent=path.slice(0,-1).reduce((v,k)=>v[k],a),key=path[path.length-1];parent[key]=typeof x==="boolean"?!x:typeof x==="number"?x+1:x===null?1:x+"-mutated";reject(a,sites,path.join("."));}
 walk(r,[]);
 for(const [i,mutate] of [a=>{a.probeCompleted=false;a.application.outcome="incomplete";a.instrumentationResultCode=0;},a=>{a.packageIdentity.apkSha256=failure.aggregate.packageIdentity.apkSha256;},a=>{a.packageIdentity.librarySha256="0".repeat(64);},a=>{a.nativeArm64Verified=true;a.physicalGpuVerified=true;},a=>{a.nativeLayerAttachmentSwitchingVerified=true;a.nativeSelectiveLayerUpdateVerified=true;},a=>{a.application.native.read0Hash=399059433;},a=>{a.application.native.returnBytesIdentical=511;},a=>{a.application.native.otherLayerBytesIdentical=255;},a=>{a.batch101BoundSubimageAcceptanceUnchanged=false;},a=>{a.fullSimultaneousRgbaCoverageVerified=true;},a=>{a.failureStage="native_texture_layers_instrumentation";}].entries()){const x=clone(r);mutate(x.aggregate);reject(x,sites,"aggregate "+i);}
 for(const [i,mutate] of [s=>s.observedSourceChannels=[0,1],s=>s.alphaBase=[255,0,0,0],s=>s.patchDelta=[32,48,16,0],s=>s.layerPhaseSequence[2]=[0,0],s=>s.hashes[0]=399059433,s=>s.nearestChangedOutputChannels=[18,0,0,0],s=>s.linearChangedOutputChannels=[0,0,32,0]].entries()){const x=clone(sites);mutate(x);reject(r,x,"sites "+i);}
 return rejected;
}

const armAppTextureLayersBaSubimageRecord=JSON.parse(readFileSync(new URL("./evidence/47716345414.json",import.meta.url),"utf8"));
const armAppTextureLayersBaSubimageArchive=verifyArmAppTextureLayersBaSubimageArchive(armAppTextureLayersBaSubimageRecord,armAppTextureLayersBaSubimageFailureRecord,armAppTextureLayersBaSubimageFailureSites);
const armAppTextureLayersBaSubimageNegatives=checkArmAppTextureLayersBaSubimageArchiveNegatives(armAppTextureLayersBaSubimageRecord,armAppTextureLayersBaSubimageFailureRecord,armAppTextureLayersBaSubimageFailureSites);

function verifyArmAppTextureLayersRgbaMrtFailureArchive(r,prior,priorSites,sites,changedChecks){
 const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP RGBA MRT FAILURE: "+msg)},clone=x=>JSON.parse(JSON.stringify(x)),canon=x=>x===null||typeof x!=="object"?x:Array.isArray(x)?x.map(canon):Object.fromEntries(Object.keys(x).sort().map(k=>[k,canon(x[k])])),equal=(a,b,msg)=>assert(JSON.stringify(canon(a))===JSON.stringify(canon(b)),msg);
 const p=prior.aggregate;assert(prior.run===47716345414&&p.arrayBaSubimageSamplingRestorationVerified===true&&p.nativeArm64Verified===false,"prior narrow acceptance");
 const expected=clone(prior),a=expected.aggregate,run=47718320796,sourceRevision="e548e687727ae825a8cd03a9c37a704f89038dcd";
 Object.assign(expected,{run,job:146299768564,sourceRevision});delete a.translatedArm64BaSubimageSamplingVerified;delete a.arrayBaSubimageSamplingRestorationVerified;
 Object.assign(a,{run:String(run),sourceRevision,evidenceKind:"owned_single_x86_64_app_translated_arm64_texture_layers_rgba_mrt",nativeEs3PbufferContextVerified:false,nativeArrayLayerStorageVerified:false,nativeArraySamplerPixelsVerified:false,nativeTextureLayerRetirementVerified:false,probeCompleted:false,translatedArm64RgbaMrtSamplingVerified:false,arrayRgbaMrtSamplingRestorationVerified:false,batch102BaSubimageAcceptanceUnchanged:true,instrumentationResultCode:0,failureStage:"native_texture_layers_instrumentation",outcome:"native_texture_layers_oracle_failed"});
 Object.assign(a.packageIdentity,{librarySha256:"6e9752afb116cc34f83983602df597487b7c5b40c47b9ddea73af300d34eb821",apkSha256:"86920c910ab7b1aaff2b0d179a99b3bbd0c194dc89e3b29be4de932a58eea863"});
 Object.assign(a.instrumentationStatus,{completionCodeCategory:"canceled",checkpointCount:17,lastCheckpoint:16,lastNativePhase:13});
 Object.assign(a.application,{outcome:"incomplete",native:{},trace:[],lastCompletedPhase:13,nativeDiagnostic:{lastCompletedPhase:13,failedCheck:44}});
 delete expected.oracleSelfTest.independentBaSubimageOracleVerified;delete expected.oracleSelfTest.variableAlphaAndBothObservedChannelsRequired;
 Object.assign(expected.oracleSelfTest,{negativeControlsRejected:295,independentRgbaMrtOracleVerified:true,twoDistinctDrawAttachmentsAndReadSelectionRequired:true,variableAlphaAndAllFourObservedChannelsRequired:true});
 equal(r,expected,"exact original incomplete report, no pixel counters or success promotion");
 const side=8,delta=[16,32,48,64],alphaBase=[64,48,4,8],sequence=[[0,0],[1,0],[0,1],[1,1],[0,1],[0,0],[1,0]],patch=(x,y)=>x>=2&&x<5&&y>=2&&y<5;
 const texel=(l,x,y,phase)=>{x=Math.min(x,7);y=Math.min(y,7);return [16+112*l+4*x,32+112*l+4*y,48+128*l+4*x+4*y,64+48*l+4*x+8*y].map((v,k)=>v+(phase&&l===0&&patch(x,y)?delta[k]:0));};
 const images=sequence.map(([l,phase])=>{const n=[],m=[];for(let y=0;y<8;y++)for(let x=0;x<8;x++){n.push(...texel(l,x,y,phase));const t=(dx,dy)=>texel(1-l,x+dx,y+dy,phase),p=t(0,0),q=t(1,0),u=t(0,1),v=t(1,1);m.push(...p.map((_,k)=>(9*p[k]+3*q[k]+3*u[k]+v[k])/16));}return n.concat(m);});
 assert(images.every(p=>p.every(v=>Number.isInteger(v)&&v>=0&&v<=255)),"expected integer bytes only");
 const fnv=p=>p.reduce((h,b)=>Math.imul(h^b,16777619)>>>0,2166136261),hashes=images.map(fnv),attachmentHashes=images.map(p=>[fnv(p.slice(0,256)),fnv(p.slice(256))]);
 const near=[0,1,2,3].map(k=>images[0].slice(0,256).filter((v,i)=>i%4===k&&v!==images[2][i]).length),linear=[0,1,2,3].map(k=>images[1].slice(256).filter((v,i)=>i%4===k&&v!==images[3][256+i]).length);
 let other=0,outside=0;for(const [before,after,nearest] of [[0,2,true],[1,3,false]])for(let i=0;i<512;i++){const x=(Math.floor((i%256)/4))%8,y=Math.floor((i%256)/32),target=nearest?i<256:i>=256,covered=nearest?patch(x,y):[0,1].some(dx=>[0,1].some(dy=>patch(x+dx,y+dy)));assert((images[before][i]!==images[after][i])===(target&&covered),"expected spatial mask");if(!target)other++;else if(!covered)outside++;}
 equal(near,[9,9,9,9],"expected nearest channels");equal(linear,[16,16,16,16],"expected linear channels");assert(other===512&&outside===412&&new Set(hashes).size===4&&hashes[0]===hashes[5]&&hashes[1]===hashes[6]&&hashes[2]===hashes[4],"expected restoration mask");
 const checks=clone(priorSites.checks);for(const check of changedChecks)checks[check.id-1]=clone(check);
 assert(checks.length===67&&checks.every((v,i)=>v.id===i+1)&&checks[43].expression.includes('glGetFragDataLocation(program,"nearestColor")==0&&glGetFragDataLocation(program,"linearColor")==1'),"original compound site");
 equal(sites,{...clone(priorSites),description:"Batch103 simultaneous RGBA update and restoration via two independent RGBA8 draw attachments and fixed NEAREST/LINEAR sampling units",checks,patchDelta:delta,hashes,observedSourceChannels:[0,1,2,3],alphaBase,nearestChangedOutputChannels:near,linearChangedOutputChannels:linear,drawAttachmentIndices:[0,1],pairBytes:512,readbackCount:14,attachmentHashes,nearestPatchChangedBytes:36,linearPatchChangedBytes:64,patchOutsideBytesIdentical:412,otherLayerBytesIdentical:512,returnBytesIdentical:1024,updatedRepeatBytesIdentical:512},"original source map and theoretical oracle");
 return {archivedRecordsChecked:1,run,lastNativePhase:13,failedCheck:44,checkpointCount:17,instrumentationResultCode:0,applicationOutcome:"incomplete",nativePixelCountersReported:false,expectedPairHashes:hashes,expectedAttachmentHashes:attachmentHashes,expectedByteComparisons:3584,arrayRgbaMrtSamplingRestorationVerified:false,probeCompleted:false,batch102BaSubimageAcceptanceUnchanged:true,rootCauseEstablished:false,nativeArm64RuntimeVerified:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppTextureLayersRgbaMrtFailureArchiveNegatives(r,prior,priorSites,sites,changedChecks){
 const clone=x=>JSON.parse(JSON.stringify(x));let rejected=0;
 function reject(a,b,label){if(JSON.stringify(a)===JSON.stringify(r)&&JSON.stringify(b)===JSON.stringify(sites))throw Error("MRT ineffective mutation "+label);let failed=false;try{verifyArmAppTextureLayersRgbaMrtFailureArchive(a,prior,priorSites,b,changedChecks)}catch(e){failed=true;}if(!failed)throw Error("MRT mutation accepted "+label);rejected++;}
 function walk(x,path,kind){if(x!==null&&typeof x==="object"){for(const k of Object.keys(x))walk(x[k],[...path,k],kind);return;}const a=kind===0?clone(r):r,b=kind===1?clone(sites):sites,root=kind===0?a:b,parent=path.slice(0,-1).reduce((v,k)=>v[k],root),key=path[path.length-1];parent[key]=typeof x==="boolean"?!x:typeof x==="number"?x+1:x===null?1:x+"-mutated";reject(a,b,kind+":"+path.join("."));}
 walk(r,[],0);walk(sites,[],1);
 for(const [i,mutate] of [a=>{a.application.native={totalByteComparisons:3584};},a=>{a.application.trace=[1];},a=>{a.application.nativeDiagnostic=null;},a=>{a.application.nativeDiagnostic.failedCheck=54;},a=>{a.probeCompleted=true;a.arrayRgbaMrtSamplingRestorationVerified=true;},a=>{a.nativeArm64Verified=true;a.sharedGameplayVerified=true;},a=>{a.batch102BaSubimageAcceptanceUnchanged=false;},a=>{delete a.failureStage;}].entries()){const x=clone(r);mutate(x.aggregate);reject(x,sites,"aggregate "+i);}
 return rejected;
}

const armAppTextureLayersRgbaMrtFailureChangedChecks=[{"id":7,"expression":"get_int(GL_DRAW_BUFFER0)==GL_COLOR_ATTACHMENT0&&get_int(GL_DRAW_BUFFER1)==GL_COLOR_ATTACHMENT1&&get_int(GL_READ_BUFFER)==GL_COLOR_ATTACHMENT0&&get_int(GL_SAMPLE_BUFFERS)==0"},{"id":8,"expression":"attach_value(attachment,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE)==GL_TEXTURE&&(GLuint)attach_value(attachment,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME)==dest[u]&&attach_value(attachment,GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LEVEL)==0"},{"id":9,"expression":"source!=dest[0]&&source!=dest[1]&&dest[0]!=dest[1]"},{"id":10,"expression":"get_int(GL_READ_BUFFER)==(GLint)(GL_COLOR_ATTACHMENT0+u)&&get_int(GL_PIXEL_PACK_BUFFER_BINDING)==0&&get_int(GL_PACK_ALIGNMENT)==1&&get_int(GL_PACK_ROW_LENGTH)==0&&get_int(GL_PACK_SKIP_PIXELS)==0&&get_int(GL_PACK_SKIP_ROWS)==0"},{"id":36,"expression":"get_int(GL_MAX_TEXTURE_SIZE)>=SIDE&&get_int(GL_MAX_ARRAY_TEXTURE_LAYERS)>=LAYERS&&get_int(GL_MAX_TEXTURE_IMAGE_UNITS)>=2&&get_int(GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS)>=2&&get_int(GL_MAX_DRAW_BUFFERS)>=2&&get_int(GL_MAX_COLOR_ATTACHMENTS)>=2"},{"id":37,"expression":"textures[0]!=0&&textures[1]!=0&&textures[2]!=0&&textures[0]!=textures[1]&&textures[0]!=textures[2]&&textures[1]!=textures[2]&&fb[0]!=0"},{"id":41,"expression":"glIsTexture(dest[u])&&tex_value(GL_TEXTURE_2D,GL_TEXTURE_IMMUTABLE_FORMAT)==GL_TRUE&&tex_value(GL_TEXTURE_2D,GL_TEXTURE_IMMUTABLE_LEVELS)==1"},{"id":44,"expression":"unit0Location>=0&&unit1Location>=0&&layerLocation>=0&&unit0Location!=unit1Location&&unit0Location!=layerLocation&&unit1Location!=layerLocation&&glGetFragDataLocation(program,\"nearestColor\")==0&&glGetFragDataLocation(program,\"linearColor\")==1"},{"id":56,"expression":"s.v[F_TOTAL_BYTE_COMPARISONS]==3584&&s.v[F_LAYER_UPLOADS]==2&&s.v[F_UPLOADED_BYTES]==584&&s.v[F_PATCH_UPLOADS]==2&&s.v[F_PATCH_UPLOADED_BYTES]==72&&s.v[F_PATCH_UPDATE_CALLS]==1&&s.v[F_PATCH_RESTORE_CALLS]==1&&s.v[F_PATCH_BOUND_UNIT_CHECKS]==8&&s.v[F_SAMPLER_OBJECTS_CREATED]==2&&s.v[F_SAMPLER_PARAMETER_CHECKS]==16&&s.v[F_SAMPLER_BINDING_CHANGES]==2&&s.v[F_UNIT0_BINDING_CHANGES]==1&&s.v[F_UNIT1_BINDING_CHANGES]==1&&s.v[F_DUAL_UNIT_DRAWS]==7&&s.v[F_UNIT_BINDING_CHECKS]==22&&s.v[F_NEAREST_PATCH_CHANGED_BYTES]==36&&s.v[F_LINEAR_PATCH_CHANGED_BYTES]==64&&s.v[F_PATCH_OUTSIDE_BYTES_IDENTICAL]==412&&s.v[F_OTHER_LAYER_BYTES_IDENTICAL]==512&&s.v[F_RETURN_BYTES_IDENTICAL]==1024&&s.v[F_UPDATED_REPEAT_BYTES_IDENTICAL]==512&&s.v[F_SAMPLER_DRAWS]==7&&s.v[F_SAMPLER_READBACKS]==14&&s.v[F_SAMPLER_TARGET_CLEARS]==14&&s.v[F_TARGET_TEXTURES_CREATED]==2&&eglGetCurrentContext()==ctx"},{"id":60,"expression":"!glIsFramebuffer(fb[0])&&!glIsTexture(source)&&!glIsTexture(dest[0])&&!glIsTexture(dest[1])&&!glIsVertexArray(vao)&&!glIsProgram(program)&&!glIsShader(vert)&&!glIsShader(frag)&&!glIsSampler(samplers[0])&&!glIsSampler(samplers[1])"}];
const armAppTextureLayersRgbaMrtFailureRecord=JSON.parse(readFileSync(new URL("./evidence/47718320796.json",import.meta.url),"utf8"));
const armAppTextureLayersRgbaMrtFailureSites=JSON.parse(readFileSync(new URL("./evidence/batch103-diagnostic-sites.json",import.meta.url),"utf8"));
const armAppTextureLayersRgbaMrtFailureArchive=verifyArmAppTextureLayersRgbaMrtFailureArchive(armAppTextureLayersRgbaMrtFailureRecord,armAppTextureLayersBaSubimageRecord,armAppTextureLayersBaSubimageFailureSites,armAppTextureLayersRgbaMrtFailureSites,armAppTextureLayersRgbaMrtFailureChangedChecks);
const armAppTextureLayersRgbaMrtFailureNegatives=checkArmAppTextureLayersRgbaMrtFailureArchiveNegatives(armAppTextureLayersRgbaMrtFailureRecord,armAppTextureLayersBaSubimageRecord,armAppTextureLayersBaSubimageFailureSites,armAppTextureLayersRgbaMrtFailureSites,armAppTextureLayersRgbaMrtFailureChangedChecks);

function verifyArmAppTextureLayersRgbaMrtInterfaceFailureArchive(r,prior,priorSites,sites){
 const assert=(ok,msg)=>{if(!ok)throw Error("ARM APP MRT INTERFACE FAILURE: "+msg)},clone=x=>JSON.parse(JSON.stringify(x)),canon=x=>x===null||typeof x!=="object"?x:Array.isArray(x)?x.map(canon):Object.fromEntries(Object.keys(x).sort().map(k=>[k,canon(x[k])])),equal=(a,b,msg)=>assert(JSON.stringify(canon(a))===JSON.stringify(canon(b)),msg);
 assert(prior.run===47718320796&&prior.aggregate.application.nativeDiagnostic.failedCheck===44&&prior.aggregate.application.lastCompletedPhase===13&&prior.aggregate.probeCompleted===false,"original failure retained");
 const expected=clone(prior),a=expected.aggregate,run=47719262027,sourceRevision="535d821fcafe04c452e373dacc6c68e028382e61";
 Object.assign(expected,{run,job:146302809345,sourceRevision});Object.assign(a,{run:String(run),sourceRevision});
 Object.assign(a.packageIdentity,{librarySha256:"44818a4a897cea623f9b0e8155bbf3754ead47702f326578506aa012478c2e35",apkSha256:"54f9868acfd547d7e4a26952b8d894708fee40e45640fae8548aa0642b40b1de"});
 a.application.nativeDiagnostic.failedCheck=54;Object.assign(expected.oracleSelfTest,{negativeControlsRejected:311,shaderInterfaceQueryErrorsAndLocationsSeparatelyRequired:true});
 equal(r,expected,"exact second canceled report, no native counters or rendering promotion");
 const expressions=["glGetError()==GL_NO_ERROR","unit0Location>=0","glGetError()==GL_NO_ERROR","unit1Location>=0","glGetError()==GL_NO_ERROR","layerLocation>=0","unit0Location!=unit1Location","unit0Location!=layerLocation","unit1Location!=layerLocation","glGetError()==GL_NO_ERROR","nearestLocation==0","glGetError()==GL_NO_ERROR","linearLocation==1"];
 const split=expressions.map((expression,i)=>({id:44+i,expression})),checks=[...clone(priorSites.checks.slice(0,43)),...split,...priorSites.checks.slice(44).map(x=>({...x,id:x.id+12}))];
 assert(checks.length===79&&checks.every((v,i)=>v.id===i+1),"consecutive diagnostic sites");
 equal(sites,{...clone(priorSites),description:"Batch103 diagnostic refinement: split compound shader interface admission at former check44, preserving all conditions and MRT behavior",checks,priorCompoundCheck:44,shaderInterfaceChecks:split.map(v=>v.id)},"only original compound check split and later IDs shifted");
 assert(a.application.nativeDiagnostic.failedCheck===54&&checks[53].expression==="nearestLocation==0"&&checks[52].expression==="glGetError()==GL_NO_ERROR","nearest output comparison after error check");
 return {archivedRecordsChecked:1,run,priorCompoundFailureRun:prior.run,priorCompoundCheck:44,failedCheck:54,failedExpression:"nearestLocation==0",lastNativePhase:13,checkpointCount:17,uniformLocationChecksPassed:true,nearestQueryReportedNoGlError:true,nearestLocationEqualsZero:false,nearestLocationValueRecorded:false,linearLocationQueryReached:false,nativePixelCountersReported:false,instrumentationResultCode:0,applicationOutcome:"incomplete",arrayRgbaMrtSamplingRestorationVerified:false,probeCompleted:false,batch102BaSubimageAcceptanceUnchanged:true,rootCauseEstablished:false,nativeArm64RuntimeVerified:false,sharedGameplayVerified:false,freshExecution:false};
}

function checkArmAppTextureLayersRgbaMrtInterfaceFailureArchiveNegatives(r,prior,priorSites,sites){
 const clone=x=>JSON.parse(JSON.stringify(x));let rejected=0;
 function reject(a,b,label){if(JSON.stringify(a)===JSON.stringify(r)&&JSON.stringify(b)===JSON.stringify(sites))throw Error("MRT split ineffective mutation "+label);let failed=false;try{verifyArmAppTextureLayersRgbaMrtInterfaceFailureArchive(a,prior,priorSites,b)}catch(e){failed=true;}if(!failed)throw Error("MRT split mutation accepted "+label);rejected++;}
 function walk(x,path,kind){if(x!==null&&typeof x==="object"){for(const k of Object.keys(x))walk(x[k],[...path,k],kind);return;}const a=kind===0?clone(r):r,b=kind===1?clone(sites):sites,root=kind===0?a:b,parent=path.slice(0,-1).reduce((v,k)=>v[k],root),key=path[path.length-1];parent[key]=typeof x==="boolean"?!x:typeof x==="number"?x+1:x===null?1:x+"-mutated";reject(a,b,kind+":"+path.join("."));}
 walk(r,[],0);walk(sites,[],1);
 for(const [i,mutate] of [a=>{a.application.nativeDiagnostic.failedCheck=53;},a=>{a.application.nativeDiagnostic.failedCheck=56;},a=>{a.application.nativeDiagnostic.nearestLocation=-1;},a=>{a.application.nativeDiagnostic.linearLocation=1;},a=>{a.application.native={totalByteComparisons:3584};},a=>{a.probeCompleted=true;a.arrayRgbaMrtSamplingRestorationVerified=true;},a=>{a.nativeArm64Verified=true;a.sharedGameplayVerified=true;},a=>{delete a.failureStage;}].entries()){const x=clone(r);mutate(x.aggregate);reject(x,sites,"aggregate "+i);}
 return rejected;
}

const armAppTextureLayersRgbaMrtInterfaceFailureRecord=JSON.parse(readFileSync(new URL("./evidence/47719262027.json",import.meta.url),"utf8"));
const armAppTextureLayersRgbaMrtInterfaceFailureSites=JSON.parse(readFileSync(new URL("./evidence/batch103-interface-diagnostic-sites.json",import.meta.url),"utf8"));
const armAppTextureLayersRgbaMrtInterfaceFailureArchive=verifyArmAppTextureLayersRgbaMrtInterfaceFailureArchive(armAppTextureLayersRgbaMrtInterfaceFailureRecord,armAppTextureLayersRgbaMrtFailureRecord,armAppTextureLayersRgbaMrtFailureSites,armAppTextureLayersRgbaMrtInterfaceFailureSites);
const armAppTextureLayersRgbaMrtInterfaceFailureNegatives=checkArmAppTextureLayersRgbaMrtInterfaceFailureArchiveNegatives(armAppTextureLayersRgbaMrtInterfaceFailureRecord,armAppTextureLayersRgbaMrtFailureRecord,armAppTextureLayersRgbaMrtFailureSites,armAppTextureLayersRgbaMrtInterfaceFailureSites);
console.log(JSON.stringify({...result,negativeControlsRejected:negatives,directWlanArchive:{...wlan,negativeControlsRejected:wlanNegatives},appArchives:{...appArchive,negativeControlsRejected:appNegatives},surfaceArchives:{...surfaceArchive,negativeControlsRejected:surfaceNegatives},presentArchive:{...presentArchive,negativeControlsRejected:presentNegatives},retireArchive:{...retireArchive,negativeControlsRejected:retireNegatives},touchArchives:{...touchArchives,negativeControlsRejected:touchNegatives},audioAdmissionArchive:{...audioAdmissionArchive,negativeControlsRejected:audioAdmissionNegatives},audioHelpArchive:{...audioHelpArchive,negativeControlsRejected:audioHelpNegatives},checkpointArchive:{...checkpointArchive,negativeControlsRejected:checkpointNegatives},coverArchive:{...coverArchive,negativeControlsRejected:coverNegatives},interceptArchive:{...interceptArchive,negativeControlsRejected:interceptNegatives},ipcArchive:{...ipcArchive,negativeControlsRejected:ipcNegatives},eglArchive:{...eglArchive,negativeControlsRejected:eglNegatives},frameArchive:{...frameArchive,negativeControlsRejected:frameNegatives},imageArchive:{...imageArchive,negativeControlsRejected:imageNegatives},streamArchive:{...streamArchive,negativeControlsRejected:streamNegatives},memoryArchive:{...memoryArchive,negativeControlsRejected:memoryNegatives},serviceRetireArchive:{...serviceRetireArchive,negativeControlsRejected:serviceRetireNegatives},eglWindowArchive:{...eglWindowArchive,negativeControlsRejected:eglWindowNegatives},assetStreamArchive:{...assetStreamArchive,negativeControlsRejected:assetStreamNegatives},jniThreadsArchive:{...jniThreadsArchive,negativeControlsRejected:jniThreadsNegatives},nativeAssetArchive:{...nativeAssetArchive,negativeControlsRejected:nativeAssetNegatives},nativeSyncArchive:{...nativeSyncArchive,negativeControlsRejected:nativeSyncNegatives},eglSharedArchive:{...eglSharedArchive,negativeControlsRejected:eglSharedNegatives},eglDepthPartialArchive:{...eglDepthPartialArchive,negativeControlsRejected:eglDepthPartialNegatives},eglDepthCompleteArchive:{...eglDepthCompleteArchive,negativeControlsRejected:eglDepthCompleteNegatives},jniBufferArchive:{...jniBufferArchive,negativeControlsRejected:jniBufferNegatives},binderReconnectArchive:{...binderReconnectArchive,negativeControlsRejected:binderReconnectNegatives},hardwareBufferArchive:{...hardwareBufferArchive,negativeControlsRejected:hardwareBufferNegatives},hardwareTransferArchive:{...hardwareTransferArchive,negativeControlsRejected:hardwareTransferNegatives},nativeLooperArchive:{...nativeLooperArchive,negativeControlsRejected:nativeLooperNegatives},nativeLoaderArchive:{...nativeLoaderArchive,negativeControlsRejected:nativeLoaderNegatives},nativeFileMappingArchive:{...nativeFileMappingArchive,negativeControlsRejected:nativeFileMappingNegatives},nativeTimerFdArchive:{...nativeTimerFdArchive,negativeControlsRejected:nativeTimerFdNegatives},nativeSeqpacketArchive:{...nativeSeqpacketArchive,negativeControlsRejected:nativeSeqpacketNegatives},eglPixelPackArchive:{...eglPixelPackArchive,negativeControlsRejected:eglPixelPackNegatives},eglVertexArrayArchive:{...eglVertexArrayArchive,negativeControlsRejected:eglVertexArrayNegatives},eglUniformRangeArchive:{...eglUniformRangeArchive,negativeControlsRejected:eglUniformRangeNegatives},armAppBridgeArchive:{...armAppBridgeArchive,negativeControlsRejected:armAppBridgeNegatives},armAppVulkanArchive:{...armAppVulkanArchive,negativeControlsRejected:armAppVulkanNegatives},armAppPresentArchive:{...armAppPresentArchive,negativeControlsRejected:armAppPresentNegatives},armAppThreadsArchive:{...armAppThreadsArchive,negativeControlsRejected:armAppThreadsNegatives},armAppBufferArchive:{...armAppBufferArchive,negativeControlsRejected:armAppBufferNegatives},armAppAssetsArchive:{...armAppAssetsArchive,negativeControlsRejected:armAppAssetsNegatives},armAppSyncArchive:{...armAppSyncArchive,negativeControlsRejected:armAppSyncNegatives},armAppLooperArchive:{...armAppLooperArchive,negativeControlsRejected:armAppLooperNegatives},armAppTimerfdArchive:{...armAppTimerfdArchive,negativeControlsRejected:armAppTimerfdNegatives},armAppFileMappingArchive:{...armAppFileMappingArchive,negativeControlsRejected:armAppFileMappingNegatives},armAppSeqpacketArchive:{...armAppSeqpacketArchive,negativeControlsRejected:armAppSeqpacketNegatives},armAppLoaderArchive:{...armAppLoaderArchive,negativeControlsRejected:armAppLoaderNegatives},armAppAtomicArchive:{...armAppAtomicArchive,negativeControlsRejected:armAppAtomicNegatives},armAppCppUnwindArchive:{...armAppCppUnwindArchive,negativeControlsRejected:armAppCppUnwindNegatives},armAppTsdArchive:{...armAppTsdArchive,negativeControlsRejected:armAppTsdNegatives},armAppHeapBuildFailureArchive:{...armAppHeapBuildFailureArchive,negativeControlsRejected:armAppHeapBuildFailureNegatives},armAppHeapArchive:{...armAppHeapArchive,negativeControlsRejected:armAppHeapNegatives},armAppZlibArchive:{...armAppZlibArchive,negativeControlsRejected:armAppZlibNegatives},armAppAhbArchive:{...armAppAhbArchive,negativeControlsRejected:armAppAhbNegatives},armAppEglArchive:{...armAppEglArchive,negativeControlsRejected:armAppEglNegatives},armAppImageArchive:{...armAppImageArchive,negativeControlsRejected:armAppImageNegatives},armAppPackArchive:{...armAppPackArchive,negativeControlsRejected:armAppPackNegatives},armAppVaoArchive:{...armAppVaoArchive,negativeControlsRejected:armAppVaoNegatives},armAppUboArchive:{...armAppUboArchive,negativeControlsRejected:armAppUboNegatives},armAppInstanceIncompleteArchive:{...armAppInstanceIncompleteArchive,negativeControlsRejected:armAppInstanceIncompleteNegatives},armAppInstanceDiagnosticArchive:{...armAppInstanceDiagnosticArchive,negativeControlsRejected:armAppInstanceDiagnosticNegatives},armAppInstanceDivisorComparisonArchive:{...armAppInstanceDivisorComparisonArchive,negativeControlsRejected:armAppInstanceDivisorComparisonNegatives},armAppInstancePixelsArchive:{...armAppInstancePixelsArchive,negativeControlsRejected:armAppInstancePixelsNegatives},armAppFeedbackArchive:{...armAppFeedbackArchive,negativeControlsRejected:armAppFeedbackNegatives},armAppResolveArchive:{...armAppResolveArchive,negativeControlsRejected:armAppResolveNegatives},armAppTextureLayersIncompleteArchive:{...armAppTextureLayersIncompleteArchive,negativeControlsRejected:armAppTextureLayersIncompleteNegatives},armAppTextureLayersDiagnosticArchive:{...armAppTextureLayersDiagnosticArchive,negativeControlsRejected:armAppTextureLayersDiagnosticNegatives},armAppTextureLayersFboCompareArchive:{...armAppTextureLayersFboCompareArchive,negativeControlsRejected:armAppTextureLayersFboCompareNegatives},x86AppTextureLayersFboControlArchive:{...x86AppTextureLayersFboControlArchive,negativeControlsRejected:x86AppTextureLayersFboControlNegatives},x86AppTextureLayersUploadControlArchive:{...x86AppTextureLayersUploadControlArchive,negativeControlsRejected:x86AppTextureLayersUploadControlNegatives},armAppTextureLayersUploadControlArchive:{...armAppTextureLayersUploadControlArchive,negativeControlsRejected:armAppTextureLayersUploadControlNegatives},x86AppTextureLayersBlitControlArchive:{...x86AppTextureLayersBlitControlArchive,negativeControlsRejected:x86AppTextureLayersBlitControlNegatives},x86AppTextureLayersBlitSourceControlArchive:{...x86AppTextureLayersBlitSourceControlArchive,negativeControlsRejected:x86AppTextureLayersBlitSourceControlNegatives},x86AppTextureLayersBlitOrderControlArchive:{...x86AppTextureLayersBlitOrderControlArchive,negativeControlsRejected:x86AppTextureLayersBlitOrderControlNegatives},x86AppTextureLayersCopySourceControlArchive:{...x86AppTextureLayersCopySourceControlArchive,negativeControlsRejected:x86AppTextureLayersCopySourceControlNegatives},armAppTextureLayersCopySourceControlArchive:{...armAppTextureLayersCopySourceControlArchive,negativeControlsRejected:armAppTextureLayersCopySourceControlNegatives},armAppTextureLayersCopyOrderControlArchive:{...armAppTextureLayersCopyOrderControlArchive,negativeControlsRejected:armAppTextureLayersCopyOrderControlNegatives},armAppTextureLayersCopyAlternatingControlArchive:{...armAppTextureLayersCopyAlternatingControlArchive,negativeControlsRejected:armAppTextureLayersCopyAlternatingControlNegatives},armAppTextureLayersCopyInterleavedControlArchive:{...armAppTextureLayersCopyInterleavedControlArchive,negativeControlsRejected:armAppTextureLayersCopyInterleavedControlNegatives},armAppTextureLayersDualCopyControlArchive:{...armAppTextureLayersDualCopyControlArchive,negativeControlsRejected:armAppTextureLayersDualCopyControlNegatives},armAppTextureLayersPartialCopyControlArchive:{...armAppTextureLayersPartialCopyControlArchive,negativeControlsRejected:armAppTextureLayersPartialCopyControlNegatives},armAppTextureLayersOverlapCopyControlArchive:{...armAppTextureLayersOverlapCopyControlArchive,negativeControlsRejected:armAppTextureLayersOverlapCopyControlNegatives},armAppTextureLayersDualPartialCopyControlArchive:{...armAppTextureLayersDualPartialCopyControlArchive,negativeControlsRejected:armAppTextureLayersDualPartialCopyControlNegatives},armAppTextureLayersFixedFboPartialCopyControlArchive:{...armAppTextureLayersFixedFboPartialCopyControlArchive,negativeControlsRejected:armAppTextureLayersFixedFboPartialCopyControlNegatives},armAppTextureLayersExplicitLodArchive:{...armAppTextureLayersExplicitLodArchive,negativeControlsRejected:armAppTextureLayersExplicitLodNegatives},armAppTextureLayersGeneratedLodArchive:{...armAppTextureLayersGeneratedLodArchive,negativeControlsRejected:armAppTextureLayersGeneratedLodNegatives},armAppTextureLayersLinearFilterArchive:{...armAppTextureLayersLinearFilterArchive,negativeControlsRejected:armAppTextureLayersLinearFilterNegatives},armAppTextureLayersTrilinearFilterArchive:{...armAppTextureLayersTrilinearFilterArchive,negativeControlsRejected:armAppTextureLayersTrilinearFilterNegatives},armAppTextureLayersImplicitLodArchive:{...armAppTextureLayersImplicitLodArchive,negativeControlsRejected:armAppTextureLayersImplicitLodNegatives},armAppTextureLayersSamplerOverrideArchive:{...armAppTextureLayersSamplerOverrideArchive,negativeControlsRejected:armAppTextureLayersSamplerOverrideNegatives},armAppTextureLayersMultiUnitSamplerArchive:{...armAppTextureLayersMultiUnitSamplerArchive,negativeControlsRejected:armAppTextureLayersMultiUnitSamplerNegatives},armAppTextureLayersBoundSubimageArchive:{...armAppTextureLayersBoundSubimageArchive,negativeControlsRejected:armAppTextureLayersBoundSubimageNegatives},armAppTextureLayersBaSubimageFailureArchive:{...armAppTextureLayersBaSubimageFailureArchive,negativeControlsRejected:armAppTextureLayersBaSubimageFailureNegatives},armAppTextureLayersBaSubimageArchive:{...armAppTextureLayersBaSubimageArchive,negativeControlsRejected:armAppTextureLayersBaSubimageNegatives},armAppTextureLayersRgbaMrtFailureArchive:{...armAppTextureLayersRgbaMrtFailureArchive,negativeControlsRejected:armAppTextureLayersRgbaMrtFailureNegatives},armAppTextureLayersRgbaMrtInterfaceFailureArchive:{...armAppTextureLayersRgbaMrtInterfaceFailureArchive,negativeControlsRejected:armAppTextureLayersRgbaMrtInterfaceFailureNegatives}},null,2));
