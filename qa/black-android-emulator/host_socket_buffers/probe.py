#!/usr/bin/env python3
"""Positive SO_SNDBUF/SO_RCVBUF values and alias/peer isolation."""
import fcntl
import hashlib
import json
import os
import platform
import socket
import sys
from pathlib import Path

# Establish explicit values, then independently change each endpoint via its aliases.
INITIAL=[[0,0,8192],[0,1,12288],[2,0,16384],[2,1,20480]]
CHANGES=[[1,0,24576],[2,1,8192],[0,1,16384],[2,0,12288]]
MESSAGES=[[1,2,37,17],[2,0,53,53],[0,2,71,89],[2,1,29,131]]
BUFFERS=[[16384,24576],[16384,24576],[32768,40960]]
class Blocked(Exception): pass

def need(ok,reason):
    if not ok: raise Blocked(reason)

def data(seed,n): return bytes((seed+31*i)%251+1 for i in range(n))
def sha(b): return hashlib.sha256(b).hexdigest()

def reference():
    values=[list(v) for v in BUFFERS];rows=[[list(v) for v in values]]
    messages=[]
    for (slot,opt,request),(sender,receiver,n,seed) in zip(CHANGES,MESSAGES):
        need(slot in (0,1,2) and opt in (0,1) and request>0,"valid_option")
        need(values[slot][opt]!=2*request,"actual_transition")
        values[slot][opt]=2*request
        if slot<2: values[1-slot][opt]=2*request
        rows.append([list(v) for v in values])
        messages.append([sender,receiver,n,sha(data(seed,n))])
    return dict(expectedInitial=INITIAL,expectedChanges=CHANGES,expectedMessages=messages,
        expectedSnapshots=rows,expectedSetCalls=8,expectedSnapshotCount=5,
        expectedSnapshotOptionReads=30,expectedSendCalls=4,expectedReceiveCalls=4,
        expectedComparedBytes=sum(x[2] for x in MESSAGES),expectedClosedSockets=3)

def self_test():
    r=reference();rows=r["expectedSnapshots"]
    need(len(INITIAL)==4 and len(CHANGES)==4,"option_counts")
    need(rows[0]==BUFFERS,"baseline")
    need(rows[1]==[[49152,24576],[49152,24576],[32768,40960]],"alias_send_change")
    need(rows[2]==[[49152,24576],[49152,24576],[32768,16384]],"peer_receive_change")
    need(rows[3]==[[49152,32768],[49152,32768],[32768,16384]],"alias_receive_change")
    need(rows[4]==[[49152,32768],[49152,32768],[24576,16384]],"peer_send_change")
    need(all(row[0]==row[1] for row in rows),"alias_model")
    need(all((a<2)!=(b<2) for a,b,n,seed in MESSAGES),"direction")
    need(len({x[3] for x in r["expectedMessages"]})==4,"message_hashes")
    need(r["expectedComparedBytes"]==190 and r["expectedSendCalls"]==r["expectedReceiveCalls"]==4,"payload_totals")
    need(r["expectedSetCalls"]==8 and r["expectedSnapshotOptionReads"]==30,"option_totals")
    need(r["expectedSnapshotCount"]==5 and r["expectedClosedSockets"]==3,"cleanup")
    print(json.dumps(dict(r,oracleSelfTestPassed=True,fixtureAssertions=12,hostSocketBuffersExecuted=False),sort_keys=True))

def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_socket_buffers",run=os.environ.get("GITHUB_RUN_ID","local"),
        sourceRevision=os.environ.get("GITHUB_SHA","local"),hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,
        hostSocketBuffersVerified=False,androidSocketBuffersExecuted=False,emulatorExecuted=False,guestBootObserved=False,
        nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,historicalRootCauseVerified=False,
        externalNetworkUsed=False,privateAssetsUsed=False,permissionsChanged=False,packageInstallAttempted=False,
        sdkProvisionAttempted=False,capacityLimitMeasured=False,receiveFlowControlVerified=False,
        systemSocketSettingsChanged=False,forceBufferOptionsUsed=False,concurrentMutationTested=False,
        deniedOperationsTested=False,timingPerformanceVerified=False,rawDescriptorsRetained=False,
        rawInodesRetained=False,rawPayloadRetained=False,cleanupError=False,allOwnedObjectsRetired=False,
        closedSockets=0,stage="admission",outcome="host_socket_buffers_blocked")
    sockets=[];initial=[];changes=[];rows=[];messages=[];sets=reads=sends=receives=compared=0
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"],"host_scope")
        need(hasattr(socket,"SO_SNDBUF") and hasattr(socket,"SO_RCVBUF"),"required_apis")
        options=[socket.SO_SNDBUF,socket.SO_RCVBUF];ref=reference();r["stage"]="owned_setup"
        left,right=socket.socketpair(socket.AF_UNIX,socket.SOCK_DGRAM|socket.SOCK_NONBLOCK|socket.SOCK_CLOEXEC)
        sockets.extend([left,right])
        duplicate=left.dup();sockets.insert(1,duplicate)
        ids=[(os.fstat(s.fileno()).st_dev,os.fstat(s.fileno()).st_ino) for s in sockets]
        need(len({s.fileno() for s in sockets})==3 and ids[0]==ids[1]!=ids[2],"owned_socket_identity")
        flags=[fcntl.fcntl(s.fileno(),fcntl.F_GETFL) for s in sockets]
        def check():
            need([(os.fstat(s.fileno()).st_dev,os.fstat(s.fileno()).st_ino) for s in sockets]==ids,"identity")
            need([fcntl.fcntl(s.fileno(),fcntl.F_GETFL) for s in sockets]==flags and
                all(not s.get_inheritable() for s in sockets) and all(v&os.O_NONBLOCK for v in flags),"unchanged_flags")
            need(all(s.getsockopt(socket.SOL_SOCKET,socket.SO_TYPE)==socket.SOCK_DGRAM for s in sockets),"socket_type")
        def setopt(row):
            nonlocal sets
            slot,opt,request=row
            sockets[slot].setsockopt(socket.SOL_SOCKET,options[opt],request);sets+=1
        def snapshot(i):
            nonlocal reads
            check()
            actual=[[s.getsockopt(socket.SOL_SOCKET,opt) for opt in options] for s in sockets]
            reads+=6
            need(actual==ref["expectedSnapshots"][i],"exact_doubled_buffers_and_isolation")
            rows.append(actual)
        for row in INITIAL:
            r["stage"]="initial_option_"+str(len(initial));setopt(row);initial.append(list(row))
        snapshot(0)
        for i,row in enumerate(CHANGES):
            r["stage"]="change_"+str(i);setopt(row);changes.append(list(row));snapshot(i+1)
            sender,receiver,n,seed=MESSAGES[i];payload=data(seed,n)
            need(sockets[sender].send(payload)==n,"exact_datagram_send");sends+=1
            got,anc,flags_recv,_=sockets[receiver].recvmsg(n+1,0)
            need(got==payload and not anc and not (flags_recv&socket.MSG_TRUNC),"exact_datagram_receive")
            receives+=1;compared+=len(got);messages.append([sender,receiver,n,sha(got)])
            check()
        need(initial==INITIAL and changes==CHANGES and rows==ref["expectedSnapshots"] and messages==ref["expectedMessages"],"complete_observation")
        need([sets,reads,sends,receives,compared]==[8,30,4,4,190],"exact_accounting")
        r.update(doubledBufferValuesVerified=True,duplicateOptionSharingVerified=True,peerOptionIsolationVerified=True,
            exactBidirectionalMessagesVerified=True,unchangedDescriptorFlagsVerified=True)
        r["stage"]="cleanup"
    except Blocked as ex: r["failureCategory"]=str(ex)
    except OSError as ex: r.update(failureCategory="owned_socket_buffer_os_error",errno=ex.errno)
    finally:
        for s in reversed(sockets):
            try: s.close();r["closedSockets"]+=1
            except OSError: r["cleanupError"]=True
        r["allOwnedObjectsRetired"]=not r["cleanupError"] and r["closedSockets"]==3
    r.update(observedInitial=initial,observedChanges=changes,observedMessages=messages,observedSnapshots=rows,
        setCalls=sets,snapshotCount=len(rows),snapshotOptionReads=reads,sendCalls=sends,receiveCalls=receives,
        comparedBytes=compared)
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_socket_buffers_oracle_pass",hostSocketBuffersVerified=True)
    return r

if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test": self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostSocketBuffersVerified"] else 1)
    else: sys.exit(2)
