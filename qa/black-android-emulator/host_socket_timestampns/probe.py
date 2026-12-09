#!/usr/bin/env python3
"""Positive local datagram SO_TIMESTAMPNS ancillary presence and alias isolation."""
import fcntl
import hashlib
import json
import os
import platform
import socket
import struct
import sys
from pathlib import Path

# Linux x86_64 LP64: SO_TIMESTAMPNS_OLD=35, native timespec = two longs.
OPTION=35
CHANGES=[[1,1],[2,1],[0,0],[2,0],[1,1]]
ROWS=[[0,0,0],[1,1,0],[1,1,1],[0,0,1],[0,0,0],[1,1,0]]
class Blocked(Exception): pass
def need(ok,reason):
    if not ok: raise Blocked(reason)
def data(seed,n): return bytes((seed+31*i)%251+1 for i in range(n))
def sha(b): return hashlib.sha256(b).hexdigest()
def plan():
    return [[i, i%2, 2, 17+3*i, 19+7*i] for i in range(6)], [[i, 2, (i+1)%2, 29+2*i, 83+11*i] for i in range(6)]
def reference():
    values=[0,0,0];rows=[values.copy()]
    for slot,v in CHANGES:
        need(values[slot]!=v,"actual_option_transition")
        values[slot]=v
        if slot<2: values[1-slot]=v
        rows.append(values.copy())
    forward,reverse=plan();messages=[]
    for i in range(6):
        for phase,sender,receiver,n,seed in (forward[i],reverse[i]):
            messages.append([phase,sender,receiver,n,sha(data(seed,n)),rows[phase][receiver]])
    return dict(expectedChanges=CHANGES,expectedSnapshots=rows,expectedMessages=messages,
        expectedSetCalls=len(CHANGES),expectedOptionReads=3*len(rows),expectedSendCalls=len(messages),
        expectedReceiveCalls=len(messages),expectedComparedBytes=sum(m[3] for m in messages),
        expectedTimestampRecords=sum(m[5] for m in messages),expectedAbsentRecords=sum(1-m[5] for m in messages),expectedClosedSockets=3)
def self_test():
    r=reference();rows=r["expectedSnapshots"];messages=r["expectedMessages"]
    need(rows==ROWS,"six_exact_snapshots")
    need(rows[0]==[0,0,0],"default_disabled")
    need(all(row[0]==row[1] for row in rows),"alias_model")
    need(rows[1][2]==0 and rows[3][2]==1,"peer_isolation")
    need(rows[4]==rows[0],"both_disabled_again")
    need([m[5] for m in messages]==[0,0,0,1,1,1,1,0,0,0,0,1],"ancillary_pattern")
    need(all((m[1]<2)!=(m[2]<2) for m in messages),"directions")
    need(len({m[4] for m in messages})==12,"distinct_hashes")
    need(r["expectedComparedBytes"]==351,"payload_accounting")
    need(r["expectedTimestampRecords"]==5 and r["expectedAbsentRecords"]==7,"record_accounting")
    need(r["expectedSetCalls"]==5 and r["expectedOptionReads"]==18,"option_accounting")
    need(r["expectedSendCalls"]==r["expectedReceiveCalls"]==12 and r["expectedClosedSockets"]==3,"operation_accounting")
    print(json.dumps(dict(r,oracleSelfTestPassed=True,fixtureAssertions=12,hostSocketTimestampExecuted=False),sort_keys=True))
def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_socket_timestampns",run=os.environ.get("GITHUB_RUN_ID","local"),
        sourceRevision=os.environ.get("GITHUB_SHA","local"),hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,
        hostSocketTimestampVerified=False,androidSocketTimestampExecuted=False,emulatorExecuted=False,guestBootObserved=False,
        nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,historicalRootCauseVerified=False,
        externalNetworkUsed=False,privateAssetsUsed=False,permissionsChanged=False,packageInstallAttempted=False,sdkProvisionAttempted=False,
        clockChanged=False,timestampAccuracyMeasured=False,timingPerformanceVerified=False,rawTimestampRetained=False,
        rawDescriptorsRetained=False,rawInodesRetained=False,rawPayloadRetained=False,concurrentMutationTested=False,
        deniedOperationsTested=False,systemSocketSettingsChanged=False,cleanupError=False,allOwnedObjectsRetired=False,
        closedSockets=0,stage="admission",outcome="host_socket_timestampns_blocked")
    sockets=[];rows=[];changes=[];messages=[];sets=reads=sends=receives=compared=present=absent=0
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"],"host_scope")
        need(struct.calcsize("@ll")==16 and struct.calcsize("P")==8 and getattr(socket,"SO_TIMESTAMPNS",OPTION)==OPTION,"native_timespec_abi")
        ref=reference();r["stage"]="owned_setup"
        left,right=socket.socketpair(socket.AF_UNIX,socket.SOCK_DGRAM|socket.SOCK_NONBLOCK|socket.SOCK_CLOEXEC)
        sockets.extend([left,right]);sockets.insert(1,left.dup())
        ids=[(os.fstat(s.fileno()).st_dev,os.fstat(s.fileno()).st_ino) for s in sockets]
        flags=[fcntl.fcntl(s.fileno(),fcntl.F_GETFL) for s in sockets]
        need(len({s.fileno() for s in sockets})==3 and ids[0]==ids[1]!=ids[2],"owned_identity")
        def check():
            need([(os.fstat(s.fileno()).st_dev,os.fstat(s.fileno()).st_ino) for s in sockets]==ids,"unchanged_identity")
            need([fcntl.fcntl(s.fileno(),fcntl.F_GETFL) for s in sockets]==flags and all(v&os.O_NONBLOCK for v in flags)
                and all(not s.get_inheritable() for s in sockets),"unchanged_flags")
            need(all(s.getsockopt(socket.SOL_SOCKET,socket.SO_TYPE)==socket.SOCK_DGRAM for s in sockets),"socket_type")
        forward,reverse=plan()
        for i in range(6):
            r["stage"]="phase_"+str(i)
            if i:
                slot,v=CHANGES[i-1];sockets[slot].setsockopt(socket.SOL_SOCKET,OPTION,v);sets+=1;changes.append([slot,v])
            check()
            actual=[s.getsockopt(socket.SOL_SOCKET,OPTION) for s in sockets];reads+=3
            need(actual==ref["expectedSnapshots"][i],"exact_options_and_isolation");rows.append(actual)
            for phase,sender,receiver,n,seed in (forward[i],reverse[i]):
                payload=data(seed,n)
                need(sockets[sender].send(payload)==n,"exact_send");sends+=1
                got,anc,rf,_=sockets[receiver].recvmsg(n+1,socket.CMSG_SPACE(16))
                need(got==payload and not (rf&(socket.MSG_TRUNC|socket.MSG_CTRUNC)),"exact_message_no_truncation")
                if actual[receiver]:
                    need(len(anc)==1 and anc[0][0:2]==(socket.SOL_SOCKET,OPTION) and len(anc[0][2])==16,"exact_timestamp_control")
                    sec,nsec=struct.unpack("@ll",anc[0][2])
                    need(sec>0 and 0<=nsec<1000000000,"valid_timespec_fields")
                    present+=1
                else:
                    need(not anc,"disabled_ancillary_absent");absent+=1
                receives+=1;compared+=len(got)
                messages.append([phase,sender,receiver,len(got),sha(got),len(anc)])
                check()
        need(rows==ref["expectedSnapshots"] and changes==CHANGES and messages==ref["expectedMessages"],"exact_observation")
        need([sets,reads,sends,receives,compared,present,absent]==[5,18,12,12,351,5,7],"exact_accounting")
        r.update(duplicateOptionSharingVerified=True,peerOptionIsolationVerified=True,exactBidirectionalMessagesVerified=True,
            timestampPresenceAbsenceVerified=True,nativeTimespecShapeVerified=True,unchangedDescriptorFlagsVerified=True)
        r["stage"]="cleanup"
    except Blocked as ex: r["failureCategory"]=str(ex)
    except OSError as ex: r.update(failureCategory="owned_socket_timestamp_os_error",errno=ex.errno)
    finally:
        for s in reversed(sockets):
            try: s.close();r["closedSockets"]+=1
            except OSError: r["cleanupError"]=True
        r["allOwnedObjectsRetired"]=not r["cleanupError"] and r["closedSockets"]==3
    r.update(observedChanges=changes,observedSnapshots=rows,observedMessages=messages,setCalls=sets,optionReads=reads,
        sendCalls=sends,receiveCalls=receives,comparedBytes=compared,timestampRecords=present,absentRecords=absent)
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_socket_timestampns_oracle_pass",hostSocketTimestampVerified=True)
    return r
if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test": self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostSocketTimestampVerified"] else 1)
    else: sys.exit(2)
