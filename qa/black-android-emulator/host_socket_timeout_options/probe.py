#!/usr/bin/env python3
"""Positive local socket timeout options: exact state, not elapsed time."""
import fcntl
import hashlib
import json
import os
import platform
import socket
import struct
import sys
from pathlib import Path

# Socket slots 0=A, 1=B, 2=duplicate of A. Option 0=receive, 1=send.
PLAN=[[0,0,1],[2,1,2],[1,0,3],[1,1,4],[2,0,0],[0,1,0],[1,0,0],[1,1,0]]
LENGTHS=[11,13,17,19,23,29,31,37,41]
TIMEVAL=struct.Struct("@ll")
OPTIONS=(socket.SO_RCVTIMEO,socket.SO_SNDTIMEO)
class Blocked(Exception): pass
def need(ok,reason):
    if not ok: raise Blocked(reason)
def data(seed,n): return bytes((seed+31*i)%251+1 for i in range(n))
def sha(b): return hashlib.sha256(b).hexdigest()
def reference():
    options=[[0,0],[0,0]];rows=[];messages=[]
    for i in range(len(PLAN)+1):
        if i:
            slot,opt,seconds=PLAN[i-1];owner=0 if slot==2 else slot
            options[owner][opt]=seconds
        rows.append([options[0].copy(),options[1].copy(),options[0].copy()])
        sender=0 if i%2==0 else 1;receiver=1-sender
        if sender==0 and i%4==2: sender=2
        if receiver==0 and i%4==3: receiver=2
        n=LENGTHS[i];seed=17+19*i
        messages.append([sender,receiver,n,seed,sha(data(seed,n))])
    return dict(expectedPlan=PLAN,expectedRows=rows,expectedMessages=messages,
        expectedSetCalls=len(PLAN),expectedSnapshots=len(rows),expectedOptionReads=6*len(rows),
        expectedAliasChecks=2*len(rows),expectedPeerIsolationChecks=len(rows),
        expectedSendCalls=len(messages),expectedReceiveCalls=len(messages),
        expectedComparedBytes=sum(LENGTHS),expectedClosedSockets=3)
def self_test():
    r=reference();rows=r["expectedRows"];messages=r["expectedMessages"]
    need(TIMEVAL.size==16,"native_timeval_size")
    need(rows[0]==rows[-1]==[[0,0],[0,0],[0,0]],"zero_defaults_restored")
    need(rows[4]==[[1,2],[3,4],[1,2]],"independent_both_options")
    need(all(row[0]==row[2] for row in rows),"alias_state")
    need([row[1] for row in rows[:3]]==[[0,0]]*3,"peer_independence")
    need([row[0] for row in rows[4:]]==[[1,2],[0,2],[0,0],[0,0],[0,0]],"independent_clear")
    need(r["expectedSetCalls"]==8 and r["expectedSnapshots"]==9,"state_counts")
    need(r["expectedOptionReads"]==54 and r["expectedAliasChecks"]==18 and r["expectedPeerIsolationChecks"]==9,"option_counts")
    need([m[:2] for m in messages]==[[0,1],[1,0],[2,1],[1,2],[0,1],[1,0],[2,1],[1,2],[0,1]],"bidirectional_alias_plan")
    need(len({m[4] for m in messages})==9,"distinct_hashes")
    need(r["expectedSendCalls"]==r["expectedReceiveCalls"]==9 and r["expectedComparedBytes"]==221,"message_counts")
    need(r["expectedClosedSockets"]==3,"retirement")
    print(json.dumps(dict(r,oracleSelfTestPassed=True,fixtureAssertions=12,hostSocketTimeoutOptionsExecuted=False),sort_keys=True))
def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_socket_timeout_options",run=os.environ.get("GITHUB_RUN_ID","local"),
        sourceRevision=os.environ.get("GITHUB_SHA","local"),hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,
        hostSocketTimeoutOptionsVerified=False,androidSocketTimeoutOptionsExecuted=False,emulatorExecuted=False,guestBootObserved=False,
        nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,historicalRootCauseVerified=False,
        externalNetworkUsed=False,privateAssetsUsed=False,permissionsChanged=False,packageInstallAttempted=False,sdkProvisionAttempted=False,
        concurrentMutationTested=False,deniedOperationsTested=False,timingPerformanceVerified=False,blockingTimeoutBehaviorTested=False,
        globalSocketSettingsChanged=False,rawDescriptorsRetained=False,rawInodesRetained=False,rawPayloadRetained=False,
        cleanupError=False,allOwnedObjectsRetired=False,stage="admission",outcome="host_socket_timeout_options_blocked")
    sockets=[];rows=[];plans=[];messages=[];sets=reads=aliases=peers=sends=receives=compared=closed=0
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"],"host_scope")
        need(TIMEVAL.size==16 and hasattr(socket,"MSG_DONTWAIT"),"native_timeval_admission")
        ref=reference();r["stage"]="owned_setup"
        left,right=socket.socketpair(socket.AF_UNIX,socket.SOCK_DGRAM|socket.SOCK_NONBLOCK|socket.SOCK_CLOEXEC)
        sockets.extend([left,right]);sockets.append(left.dup())
        for s in sockets: s.setblocking(False)
        def identity(s):
            st=os.fstat(s.fileno());return st.st_dev,st.st_ino
        def flags(s):
            fd=s.fileno()
            fl=fcntl.fcntl(fd,fcntl.F_GETFL);fdfl=fcntl.fcntl(fd,fcntl.F_GETFD)
            need(fl&os.O_NONBLOCK and fdfl&fcntl.FD_CLOEXEC,"owned_descriptor_flags")
            need(s.getsockopt(socket.SOL_SOCKET,socket.SO_TYPE)==socket.SOCK_DGRAM,"owned_socket_type")
            return fl,fdfl
        identities=[identity(s) for s in sockets];initial_flags=[flags(s) for s in sockets]
        need(identities[0]==identities[2] and identities[0]!=identities[1],"owned_socket_identity")
        need(len({s.fileno() for s in sockets})==3,"distinct_descriptors")
        for i,wanted in enumerate(ref["expectedRows"]):
            r["stage"]="snapshot_"+str(i)
            if i:
                slot,opt,seconds=PLAN[i-1]
                sockets[slot].setsockopt(socket.SOL_SOCKET,OPTIONS[opt],TIMEVAL.pack(seconds,0))
                sets+=1;plans.append([slot,opt,seconds])
            row=[]
            for s in sockets:
                values=[]
                for opt in OPTIONS:
                    raw=s.getsockopt(socket.SOL_SOCKET,opt,TIMEVAL.size)
                    need(len(raw)==TIMEVAL.size,"exact_timeval_size")
                    seconds,useconds=TIMEVAL.unpack(raw)
                    need(seconds>=0 and useconds==0,"whole_second_timeval")
                    values.append(seconds);reads+=1
                row.append(values)
            need(row==wanted,"exact_option_state")
            for opt in range(2):
                need(row[0][opt]==row[2][opt],"alias_option_equality");aliases+=1
            need(row[1]==wanted[1],"exact_peer_state");peers+=1
            need([identity(s) for s in sockets]==identities and [flags(s) for s in sockets]==initial_flags,"unchanged_identity_flags")
            rows.append(row)
            sender,receiver,n,seed,digest=ref["expectedMessages"][i]
            payload=data(seed,n)
            need(sockets[sender].send(payload,socket.MSG_DONTWAIT)==n,"exact_datagram_send");sends+=1
            got=sockets[receiver].recv(n+1,socket.MSG_DONTWAIT);receives+=1
            need(got==payload and sha(got)==digest,"exact_datagram_receive");compared+=len(got)
            messages.append([sender,receiver,len(got),seed,sha(got)])
        need(rows==ref["expectedRows"] and plans==PLAN and messages==ref["expectedMessages"],"exact_observation")
        need([sets,reads,aliases,peers,sends,receives,compared]==[8,54,18,9,9,9,221],"exact_accounting")
        r.update(exactTimeoutOptionsVerified=True,independentSendReceiveOptionsVerified=True,
            duplicatedDescriptorOptionSharingVerified=True,peerOptionIsolationVerified=True,
            defaultOptionsRestoredVerified=True,unchangedIdentityFlagsVerified=True,exactBidirectionalDatagramsVerified=True)
        r["stage"]="cleanup"
    except Blocked as ex: r["failureCategory"]=str(ex)
    except OSError as ex: r.update(failureCategory="owned_socket_option_os_error",errno=ex.errno)
    finally:
        for s in reversed(sockets):
            try: s.close();closed+=1
            except OSError: r["cleanupError"]=True
        r["allOwnedObjectsRetired"]=not r["cleanupError"] and closed==3
    r.update(observedPlan=plans,observedRows=rows,observedMessages=messages,setCalls=sets,snapshots=len(rows),
        optionReads=reads,aliasChecks=aliases,peerIsolationChecks=peers,sendCalls=sends,receiveCalls=receives,
        comparedBytes=compared,closedSockets=closed)
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_socket_timeout_options_oracle_pass",hostSocketTimeoutOptionsVerified=True)
    return r
if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test": self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostSocketTimeoutOptionsVerified"] else 1)
    else: sys.exit(2)
