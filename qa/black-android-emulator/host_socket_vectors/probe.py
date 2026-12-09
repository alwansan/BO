#!/usr/bin/env python3
"""Positive local datagram scatter/gather, including zero-length vectors."""
import fcntl
import hashlib
import json
import os
import platform
import select
import socket
import sys
from pathlib import Path

PLAN=[[0,[7,0,13,9],[5,0,11,20],17],
      [1,[0,17,3],[0,8,12],53],
      [0,[23,1,0,15],[10,10,0,25],89],
      [1,[0,0,0],[4,0,7],131]]
PREFIX=b"\xa1"*4
SUFFIX=b"\xb2"*5
FILL=0xc3
class Blocked(Exception): pass
def need(ok,reason):
    if not ok: raise Blocked(reason)
def data(seed,n): return bytes((seed+31*i)%251+1 for i in range(n))
def sha(b): return hashlib.sha256(b).hexdigest()
def reference():
    rows=[];ready=[[]];payload_bytes=source_bytes=destination_bytes=untouched=source_guard=destination_guard=send_vectors=receive_vectors=0
    for direction,lengths,capacities,seed in PLAN:
        total=sum(lengths);capacity=sum(capacities);need(total<=capacity,"valid_capacity")
        payload=data(seed,total);cursor=0;counts=[]
        for cap in capacities:
            n=min(cap,total-cursor);counts.append(n);cursor+=n
        need(cursor==total,"complete_distribution")
        rows.append([direction,lengths,capacities,counts,total,sha(payload)])
        ready.extend([[1-direction],[]]);payload_bytes+=total;untouched+=capacity-total
        send_vectors+=len(lengths);receive_vectors+=len(capacities)
        source_guard+=9*len(lengths);destination_guard+=9*len(capacities)
        source_bytes+=total+9*len(lengths);destination_bytes+=capacity+9*len(capacities)
    return dict(expectedPlan=PLAN,expectedRows=rows,expectedReadiness=ready,expectedSendCalls=len(rows),
        expectedReceiveCalls=len(rows),expectedSendVectors=send_vectors,expectedReceiveVectors=receive_vectors,
        expectedPayloadBytes=payload_bytes,expectedSourceComparisons=source_bytes,expectedDestinationComparisons=destination_bytes,
        expectedSourceGuardBytes=source_guard,expectedDestinationGuardBytes=destination_guard,
        expectedUntouchedDestinationBytes=untouched,expectedPollViews=2*len(ready),expectedClosedSockets=2)
def self_test():
    r=reference();rows=r["expectedRows"]
    need([row[4] for row in rows]==[29,20,39,0],"lengths")
    need([row[3] for row in rows]==[[5,0,11,13],[0,8,12],[10,10,0,19],[0,0,0]],"distributed_lengths")
    need([row[0] for row in rows]==[0,1,0,1],"directions")
    need(len({row[5] for row in rows})==4,"distinct_hashes")
    need(r["expectedPayloadBytes"]==88,"payload")
    need(r["expectedSendVectors"]==14 and r["expectedReceiveVectors"]==14,"vectors")
    need(r["expectedSourceGuardBytes"]==r["expectedDestinationGuardBytes"]==126,"guards")
    need(r["expectedUntouchedDestinationBytes"]==24,"untouched")
    need(r["expectedSourceComparisons"]==214 and r["expectedDestinationComparisons"]==238,"comparison_accounting")
    need(r["expectedReadiness"]==[[],[1],[],[0],[],[1],[],[0],[]],"readiness")
    need(r["expectedPollViews"]==18,"poll_accounting")
    need(r["expectedSendCalls"]==r["expectedReceiveCalls"]==4 and r["expectedClosedSockets"]==2,"operations")
    print(json.dumps(dict(r,oracleSelfTestPassed=True,fixtureAssertions=12,hostSocketVectorsExecuted=False),sort_keys=True))
def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_socket_vectors",run=os.environ.get("GITHUB_RUN_ID","local"),
        sourceRevision=os.environ.get("GITHUB_SHA","local"),hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,
        hostSocketVectorsVerified=False,androidSocketVectorsExecuted=False,emulatorExecuted=False,guestBootObserved=False,
        nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,historicalRootCauseVerified=False,
        externalNetworkUsed=False,privateAssetsUsed=False,permissionsChanged=False,packageInstallAttempted=False,sdkProvisionAttempted=False,
        concurrentMutationTested=False,deniedOperationsTested=False,timingPerformanceVerified=False,truncationTested=False,
        rawDescriptorsRetained=False,rawInodesRetained=False,rawPayloadRetained=False,cleanupError=False,allOwnedObjectsRetired=False,
        closedSockets=0,stage="admission",outcome="host_socket_vectors_blocked")
    sockets=[];rows=[];readiness=[];plans=[]
    sends=receives=send_vectors=receive_vectors=payload_bytes=source_cmp=dest_cmp=source_guard=dest_guard=untouched=0
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"],"host_scope")
        need(hasattr(socket.socket,"sendmsg") and hasattr(socket.socket,"recvmsg_into"),"required_apis")
        ref=reference();r["stage"]="owned_setup"
        sockets.extend(socket.socketpair(socket.AF_UNIX,socket.SOCK_DGRAM|socket.SOCK_NONBLOCK|socket.SOCK_CLOEXEC))
        ids=[(os.fstat(s.fileno()).st_dev,os.fstat(s.fileno()).st_ino) for s in sockets]
        flags=[fcntl.fcntl(s.fileno(),fcntl.F_GETFL) for s in sockets]
        need(len({s.fileno() for s in sockets})==2 and len(set(ids))==2,"distinct_owned_sockets")
        def check():
            need([(os.fstat(s.fileno()).st_dev,os.fstat(s.fileno()).st_ino) for s in sockets]==ids,"unchanged_identity")
            need([fcntl.fcntl(s.fileno(),fcntl.F_GETFL) for s in sockets]==flags and all(v&os.O_NONBLOCK for v in flags)
                and all(not s.get_inheritable() for s in sockets),"unchanged_flags")
            need(all(s.getsockopt(socket.SOL_SOCKET,socket.SO_TYPE)==socket.SOCK_DGRAM for s in sockets),"socket_type")
        def poll_snapshot():
            check();p=select.poll();lookup={}
            for i,s in enumerate(sockets): lookup[s.fileno()]=i;p.register(s.fileno(),select.POLLIN)
            events=p.poll(0)
            need(all(fd in lookup and mask==select.POLLIN for fd,mask in events),"exact_poll_mask")
            row=sorted(lookup[fd] for fd,_ in events)
            need(row==ref["expectedReadiness"][len(readiness)],"exact_readiness");readiness.append(row)
        poll_snapshot()
        for i,(direction,lengths,capacities,seed) in enumerate(PLAN):
            r["stage"]="record_"+str(i)
            total=sum(lengths);payload=data(seed,total);cursor=0;source=[];source_expected=[]
            for n in lengths:
                image=PREFIX+payload[cursor:cursor+n]+SUFFIX
                source.append(bytearray(image));source_expected.append(image);cursor+=n
            destination=[bytearray(PREFIX+bytes([FILL])*cap+SUFFIX) for cap in capacities]
            send_views=[memoryview(b)[4:4+n] for b,n in zip(source,lengths)]
            receive_views=[memoryview(b)[4:4+cap] for b,cap in zip(destination,capacities)]
            try:
                need(sockets[direction].sendmsg(send_views)==total,"exact_gather_send")
                sends+=1;send_vectors+=len(send_views);poll_snapshot()
                got,anc,flags_recv,_=sockets[1-direction].recvmsg_into(receive_views,0)
                need(got==total and not anc and flags_recv==0,"exact_scatter_receive")
                receives+=1;receive_vectors+=len(receive_views)
                cursor=0;counts=[];actual_parts=[]
                for cap,b in zip(capacities,destination):
                    n=min(cap,total-cursor);part=payload[cursor:cursor+n]
                    expected=PREFIX+part+bytes([FILL])*(cap-n)+SUFFIX
                    need(bytes(b)==expected,"exact_scatter_and_untouched_guards")
                    actual_parts.append(bytes(b[4:4+n]));counts.append(n);cursor+=n
                    dest_cmp+=len(b);dest_guard+=9;untouched+=cap-n
                need(cursor==total and b"".join(actual_parts)==payload,"exact_reassembled_payload")
                for b,expected in zip(source,source_expected):
                    need(bytes(b)==expected,"source_unchanged")
                    source_cmp+=len(b);source_guard+=9
                payload_bytes+=got;rows.append([direction,lengths,capacities,counts,got,sha(b"".join(actual_parts))])
                plans.append([direction,lengths,capacities,seed]);poll_snapshot()
            finally:
                for v in send_views+receive_views: v.release()
        need(rows==ref["expectedRows"] and readiness==ref["expectedReadiness"] and plans==PLAN,"exact_observation")
        need([sends,receives,send_vectors,receive_vectors,payload_bytes,source_cmp,dest_cmp,source_guard,dest_guard,untouched]==
            [4,4,14,14,88,214,238,126,126,24],"exact_accounting")
        r.update(exactGatherScatterVerified=True,zeroLengthVectorsVerified=True,zeroLengthDatagramVerified=True,
            sourceUnchangedVerified=True,destinationGuardsVerified=True,unwrittenDestinationVerified=True,
            exactBidirectionalDatagramsVerified=True,unchangedDescriptorFlagsVerified=True)
        r["stage"]="cleanup"
    except Blocked as ex: r["failureCategory"]=str(ex)
    except OSError as ex: r.update(failureCategory="owned_socket_vectors_os_error",errno=ex.errno)
    finally:
        for s in reversed(sockets):
            try: s.close();r["closedSockets"]+=1
            except OSError: r["cleanupError"]=True
        r["allOwnedObjectsRetired"]=not r["cleanupError"] and r["closedSockets"]==2
    r.update(observedPlan=plans,observedRows=rows,observedReadiness=readiness,sendCalls=sends,receiveCalls=receives,
        sendVectors=send_vectors,receiveVectors=receive_vectors,payloadBytes=payload_bytes,sourceComparisons=source_cmp,
        destinationComparisons=dest_cmp,sourceGuardBytes=source_guard,destinationGuardBytes=dest_guard,
        untouchedDestinationBytes=untouched,pollViews=2*len(readiness))
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_socket_vectors_oracle_pass",hostSocketVectorsVerified=True)
    return r
if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test": self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostSocketVectorsVerified"] else 1)
    else: sys.exit(2)
