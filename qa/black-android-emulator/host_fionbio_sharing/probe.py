#!/usr/bin/env python3
"""FIONBIO on two owned AF_UNIX datagram descriptions and their duplicates."""
import fcntl
import hashlib
import json
import os
import platform
import socket
import struct
import sys
import termios
from pathlib import Path

# Logical slots A, A duplicate, B, B duplicate. No raw descriptor numbers retained.
GROUPS=[0,0,1,1]
TOGGLES=[[1,1],[3,1],[0,0],[2,0]]
MODES=[[0,0,0,0],[1,1,0,0],[1,1,1,1],[0,0,1,1],[0,0,0,0]]
SPECS=[[[0,3,17,17],[2,1,59,19]],
       [[1,2,113,23],[3,0,149,27]],
       [[0,3,197,29],[2,1,31,13]],
       [[1,2,71,31],[3,0,101,41]],
       [[0,3,131,37],[2,1,181,11]]]
BUFFER=64
SENTINEL=0xa5
PAYLOAD=248
COMPARED=640

class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok: raise Blocked(reason)

def data(seed,n):
    return bytes((seed+31*i)%251+1 for i in range(n))

def sha(b): return hashlib.sha256(b).hexdigest()

def filled(b): return b+bytes([SENTINEL])*(BUFFER-len(b))

def model():
    state=[0,0];modes=[list(MODES[0])]
    for slot,val in TOGGLES:
        state[GROUPS[slot]]=val
        modes.append([state[g] for g in GROUPS])
    hashes=[[sha(filled(data(seed,n))) for _,_,seed,n in row] for row in SPECS]
    lengths=[[n for _,_,_,n in row] for row in SPECS]
    return modes,hashes,lengths

def reference():
    modes,hashes,lengths=model()
    return dict(expectedIdentityGroups=GROUPS,expectedToggles=TOGGLES,expectedModes=modes,
        expectedTransferSpecs=SPECS,expectedReadLengths=lengths,expectedReadBufferSha256=hashes,
        expectedIoctlCalls=4,expectedModeSnapshots=5,expectedSendCalls=10,expectedReadCalls=10,
        expectedPayloadBytes=PAYLOAD,expectedComparedBytes=COMPARED,expectedClosedDescriptors=4)

def self_test():
    r=reference()
    assert GROUPS==[0,0,1,1]
    assert len(TOGGLES)==4
    assert r["expectedModes"]==MODES
    assert len(MODES)==len(SPECS)==5
    assert MODES[1]==[1,1,0,0]
    assert MODES[2]==[1,1,1,1]
    assert MODES[3]==[0,0,1,1] and MODES[4]==MODES[0]
    assert all(GROUPS[a]!=GROUPS[b] for row in SPECS for a,b,_,_ in row)
    assert all({GROUPS[a] for a,_,_,_ in row}=={0,1} for row in SPECS)
    assert all(0<n<BUFFER for row in SPECS for _,_,_,n in row)
    assert sum(n for row in SPECS for _,_,_,n in row)==PAYLOAD
    assert sum(map(len,SPECS))==10 and 10*BUFFER==COMPARED
    assert len(r["expectedReadBufferSha256"])==5 and all(len(row)==2 for row in r["expectedReadBufferSha256"])
    assert r["expectedClosedDescriptors"]==4
    print(json.dumps(dict(r,oracleSelfTestPassed=True,fixtureAssertions=14,hostFionbioSharingExecuted=False),sort_keys=True))

def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_fionbio_sharing",run=os.environ.get("GITHUB_RUN_ID","local"),
        sourceRevision=os.environ.get("GITHUB_SHA","local"),hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,
        hostFionbioSharingVerified=False,androidFionbioSharingExecuted=False,emulatorExecuted=False,guestBootObserved=False,
        nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,historicalRootCauseVerified=False,
        externalNetworkUsed=False,privateAssetsUsed=False,permissionsChanged=False,packageInstallAttempted=False,
        sdkProvisionAttempted=False,emptyBlockingReadAttempted=False,deniedOperationsTested=False,
        concurrentMutationTested=False,crossProcessInheritanceTested=False,timingPerformanceVerified=False,
        rawDescriptorsRetained=False,rawInodesRetained=False,rawAddressesRetained=False,rawPayloadRetained=False,
        cleanupError=False,allOwnedObjectsRetired=False,closedDescriptors=0,
        stage="admission",outcome="host_fionbio_sharing_blocked")
    owned=[];sockets=[];modes=[];toggles=[];specs=[];lengths=[];hashes=[]
    sent=received=compared=send_calls=read_calls=0
    def add(fd):
        owned.append(fd);need(not os.get_inheritable(fd),"cloexec");return fd
    def snapshot(i):
        nonlocal sent,received,compared,send_calls,read_calls
        flags=[fcntl.fcntl(fd,fcntl.F_GETFL) for fd in fds]
        mode=[int(bool(x&os.O_NONBLOCK)) for x in flags]
        need(mode==MODES[i],"exact_shared_modes")
        need([x&~os.O_NONBLOCK for x in flags]==base_flags,"unchanged_other_status_flags")
        need(all(not os.get_inheritable(fd) for fd in fds),"unchanged_cloexec")
        need([(os.fstat(fd).st_dev,os.fstat(fd).st_ino) for fd in fds]==identities,"unchanged_identity")
        modes.append(mode)
        observed=[];row_len=[];row_hash=[]
        for sender,receiver,seed,n in SPECS[i]:
            b=data(seed,n);got=os.write(fds[sender],b);need(got==n,"exact_datagram_write")
            send_calls+=1;sent+=got
            buf=bytearray([SENTINEL])*BUFFER
            got=os.readv(fds[receiver],[buf])
            need(got==n and bytes(buf)==filled(b),"exact_datagram_and_tail")
            read_calls+=1;received+=got;compared+=len(buf)
            observed.append([sender,receiver,seed,got]);row_len.append(got);row_hash.append(sha(buf))
        specs.append(observed);lengths.append(row_len);hashes.append(row_hash)
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"],"unsupported_host_scope")
        need(hasattr(termios,"FIONBIO") and struct.calcsize("@i")==4,"ioctl_abi")
        r["stage"]="owned_setup"
        sockets.extend(socket.socketpair(socket.AF_UNIX,socket.SOCK_DGRAM|socket.SOCK_CLOEXEC))
        for s in sockets:
            need(s.getsockopt(socket.SOL_SOCKET,socket.SO_TYPE)==socket.SOCK_DGRAM and s.getblocking(),"owned_blocking_datagram")
            # Bound any unexpected blocking failure without using time as an oracle.
            s.setsockopt(socket.SOL_SOCKET,socket.SO_RCVTIMEO,struct.pack("@ll",2,0))
            s.setsockopt(socket.SOL_SOCKET,socket.SO_SNDTIMEO,struct.pack("@ll",2,0))
        a=add(sockets[0].detach());b=add(sockets[1].detach())
        a2=add(os.dup(a));b2=add(os.dup(b));fds=[a,a2,b,b2]
        identities=[(os.fstat(fd).st_dev,os.fstat(fd).st_ino) for fd in fds]
        need(identities[0]==identities[1] and identities[2]==identities[3] and identities[0]!=identities[2],"owned_description_groups")
        base_flags=[fcntl.fcntl(fd,fcntl.F_GETFL) for fd in fds]
        need(all(not x&os.O_NONBLOCK for x in base_flags),"initial_blocking_modes")
        r["stage"]="initial_snapshot";snapshot(0)
        for i,(slot,value) in enumerate(TOGGLES):
            r["stage"]="toggle_"+str(i)
            fcntl.ioctl(fds[slot],termios.FIONBIO,struct.pack("@i",value))
            toggles.append([slot,value]);snapshot(i+1)
        ref=reference()
        need(modes==MODES and toggles==TOGGLES and specs==SPECS and lengths==ref["expectedReadLengths"] and
             hashes==ref["expectedReadBufferSha256"] and sent==received==PAYLOAD and
             compared==COMPARED and send_calls==read_calls==10,"exact_accounting")
        r.update(observedIdentityGroups=GROUPS,observedToggles=toggles,observedModes=modes,
            observedTransferSpecs=specs,observedReadLengths=lengths,observedReadBufferSha256=hashes,
            ioctlCalls=len(toggles),modeSnapshots=len(modes),sendCalls=send_calls,readCalls=read_calls,
            payloadBytes=received,comparedBytes=compared,duplicateModeSharingVerified=True,
            independentPeerModeIsolationVerified=True,blockingRestorationVerified=True,
            validTransfersInAllModesVerified=True,unchangedOtherFlagsIdentityVerified=True,
            untouchedReadBufferTailsVerified=True,cloexecVerified=True)
        r["stage"]="cleanup"
    except Blocked as ex:
        r["failureCategory"]=str(ex)
    except OSError as ex:
        r.update(failureCategory="owned_fionbio_api_error",errno=ex.errno)
    finally:
        for fd in reversed(owned):
            try: os.close(fd);r["closedDescriptors"]+=1
            except OSError: r["cleanupError"]=True
        for s in sockets:
            try: s.close()
            except OSError: r["cleanupError"]=True
        r["allOwnedObjectsRetired"]=(r["closedDescriptors"]==4 and not r["cleanupError"])
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_fionbio_sharing_oracle_pass",hostFionbioSharingVerified=True)
    return r

if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test": self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostFionbioSharingVerified"] else 1)
    else: sys.exit(2)
