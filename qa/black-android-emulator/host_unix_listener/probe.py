#!/usr/bin/env python3
"""Owned AF_UNIX listener alias queue and accepted stream survival."""
import fcntl
import hashlib
import json
import os
import platform
import select
import socket
import sys
import tempfile
from pathlib import Path

ACTIONS=[["listen",1],["connect",0],["connect",1],["accept",1,0],
    ["connect",2],["accept",0,1],["accept",1,2],["close",0],["close",1]]
MESSAGES=[[0,0,3,19,17],[0,1,4,23,47],[0,2,5,31,77],
    [1,3,0,37,107],[1,4,1,41,137],[1,5,2,43,167]]
LISTENER_ROWS=[[0,0],[1,1],[1,1],[1,1],[1,1],[1,1],[0,0]]
class Blocked(Exception): pass
def need(ok,reason):
    if not ok: raise Blocked(reason)
def data(seed,n): return bytes((seed+31*i)%251+1 for i in range(n))
def sha(b): return hashlib.sha256(b).hexdigest()
def reference():
    q=[];rows=[];accepted=[];actions=[]
    for act in ACTIONS:
        kind=act[0]
        if kind=="connect": q.append(act[1])
        elif kind=="accept":
            need(q and q.pop(0)==act[2],"reference_fifo");accepted.append(act[2])
        elif kind=="close": need(not q,"reference_drained")
        else: need(kind=="listen","reference_listen")
        actions.append(list(act))
        if kind!="close": rows.append([int(bool(q))]*2)
    messages=[[phase,sender,receiver,n,sha(data(seed,n))] for phase,sender,receiver,n,seed in MESSAGES]
    readiness=[row for _,_,receiver,_,_ in MESSAGES for row in ([receiver],[])]
    return dict(expectedActions=actions,expectedListenerRows=rows,expectedAcceptedOrder=accepted,
        expectedMessages=messages,expectedDataReadiness=readiness,expectedComparedBytes=sum(m[3] for m in messages),
        expectedAcceptConnRows=[[0,0],[1,1],[0,0,0],[0,0,0]],expectedOptionReads=10,
        expectedNameChecks=32,expectedConnectCalls=3,expectedAcceptCalls=3,expectedSendCalls=6,expectedReceiveMessages=6,
        expectedListenerPollViews=len(rows)*2,expectedDataPollViews=len(readiness)*6,expectedClosedSockets=8)
def self_test():
    r=reference()
    need(r["expectedActions"]==ACTIONS,"actions")
    need(r["expectedListenerRows"]==LISTENER_ROWS,"listener_rows")
    need(r["expectedAcceptedOrder"]==[0,1,2],"accept_order")
    need(r["expectedAcceptConnRows"]==[[0,0],[1,1],[0,0,0],[0,0,0]],"acceptconn")
    need([x[0] for x in MESSAGES]==[0,0,0,1,1,1],"two_phases")
    need(all((a+3==b or b+3==a) for _,a,b,_,_ in MESSAGES),"paired_slots")
    need(len({m[4] for m in r["expectedMessages"]})==6,"distinct_payloads")
    need(r["expectedComparedBytes"]==194,"payload_accounting")
    need(r["expectedDataReadiness"]==[[3],[],[4],[],[5],[],[0],[],[1],[],[2],[]],"data_isolation")
    need(r["expectedListenerPollViews"]==14 and r["expectedDataPollViews"]==72,"poll_accounting")
    need(r["expectedOptionReads"]==10 and r["expectedNameChecks"]==32,"metadata_accounting")
    need(r["expectedConnectCalls"]==r["expectedAcceptCalls"]==3 and r["expectedSendCalls"]==r["expectedReceiveMessages"]==6 and r["expectedClosedSockets"]==8,"operation_accounting")
    print(json.dumps(dict(r,oracleSelfTestPassed=True,fixtureAssertions=12,hostUnixListenerExecuted=False),sort_keys=True))
def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_unix_listener",run=os.environ.get("GITHUB_RUN_ID","local"),
        sourceRevision=os.environ.get("GITHUB_SHA","local"),hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,
        hostUnixListenerVerified=False,androidUnixListenerExecuted=False,emulatorExecuted=False,guestBootObserved=False,
        nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,historicalRootCauseVerified=False,
        externalNetworkUsed=False,privateAssetsUsed=False,permissionsChanged=False,packageInstallAttempted=False,sdkProvisionAttempted=False,
        backlogCapacityMeasured=False,concurrentMutationTested=False,deniedOperationsTested=False,timingPerformanceVerified=False,
        rawNamesRetained=False,rawPathsRetained=False,rawDescriptorsRetained=False,rawInodesRetained=False,rawPayloadRetained=False,
        cleanupError=False,allOwnedObjectsRetired=False,temporaryDirectoryRetired=False,closedSockets=0,
        stage="admission",outcome="host_unix_listener_blocked")
    owned=[];temp=None;root=None;clients=[];accepted=[];listener_rows=[];actions=[];accepted_order=[];messages=[];data_rows=[];option_rows=[]
    options=names=connects=accepts=sends=receive_messages=recv_calls=compared=0
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"],"host_scope")
        need(socket.getdefaulttimeout() is None and hasattr(socket,"SO_ACCEPTCONN"),"api_admission")
        ref=reference();r["stage"]="owned_setup"
        temp=tempfile.TemporaryDirectory(prefix="black-listener-")
        root=Path(temp.name);server_name=str(root/"server");client_names=[str(root/("client"+str(i))) for i in range(3)]
        need(all(len(os.fsencode(name))<108 for name in [server_name,*client_names]),"owned_name_length")
        def new_socket():
            s=socket.socket(socket.AF_UNIX,socket.SOCK_STREAM|socket.SOCK_NONBLOCK|socket.SOCK_CLOEXEC)
            owned.append(s);return s
        def check_name(actual,expected):
            nonlocal names
            need(actual==expected,"exact_owned_name");names+=1
        def check_socket(s):
            need(s.fileno()>=0 and not s.get_inheritable() and bool(fcntl.fcntl(s.fileno(),fcntl.F_GETFL)&os.O_NONBLOCK)
                and s.getsockopt(socket.SOL_SOCKET,socket.SO_TYPE)==socket.SOCK_STREAM,"owned_socket_flags_type")
        def identity(s):
            st=os.fstat(s.fileno());return st.st_dev,st.st_ino
        def option_snapshot(slots,index):
            nonlocal options
            row=[s.getsockopt(socket.SOL_SOCKET,socket.SO_ACCEPTCONN) for s in slots];options+=len(row)
            need(row==ref["expectedAcceptConnRows"][index],"acceptconn_state");option_rows.append(row)
        def ready(slots):
            p=select.poll();lookup={}
            for i,s in enumerate(slots):
                check_socket(s);fd=s.fileno();need(fd not in lookup,"distinct_poll_descriptor")
                lookup[fd]=i;p.register(fd,select.POLLIN)
            events=p.poll(0)
            need(all(fd in lookup and mask==select.POLLIN for fd,mask in events),"exact_poll_mask")
            return sorted(lookup[fd] for fd,_ in events)
        def listener_snapshot():
            i=len(listener_rows);got=ready(listeners);row=[int(k in got) for k in range(2)]
            need(row==ref["expectedListenerRows"][i],"exact_listener_readiness");listener_rows.append(row)
        def retire(s):
            need(s.fileno()>=0,"retire_owned_live_socket")
            s.close();r["closedSockets"]+=1
        left=new_socket();left.bind(server_name)
        alias=left.dup();owned.append(alias);listeners=[left,alias]
        need(left.fileno()!=alias.fileno() and identity(left)==identity(alias),"listener_alias_identity")
        for s in listeners: check_socket(s);check_name(s.getsockname(),server_name)
        option_snapshot(listeners,0)
        alias.listen(4);actions.append(["listen",1]);option_snapshot(listeners,1);listener_snapshot()
        for name in client_names:
            s=new_socket();s.bind(name);check_socket(s);check_name(s.getsockname(),name);clients.append(s)
        option_snapshot(clients,2)
        r["stage"]="accept_queue"
        for act in ACTIONS[1:7]:
            kind=act[0]
            if kind=="connect":
                i=act[1];clients[i].connect(server_name);connects+=1
                check_name(clients[i].getsockname(),client_names[i]);check_name(clients[i].getpeername(),server_name)
            else:
                index,i=act[1:];s,peer=listeners[index].accept();owned.append(s);accepts+=1
                need(not s.get_inheritable(),"accepted_cloexec");s.setblocking(False);check_socket(s)
                check_name(peer,client_names[i]);check_name(s.getpeername(),client_names[i]);check_name(s.getsockname(),server_name)
                accepted.append(s);accepted_order.append(i)
            actions.append(list(act));listener_snapshot()
        option_snapshot(accepted,3)
        endpoints=clients+accepted
        need(len({identity(s) for s in endpoints+[left]})==7 and len({s.fileno() for s in owned})==8,"distinct_owned_connections")
        ids=[identity(s) for s in endpoints]
        def exchange(plan):
            nonlocal sends,receive_messages,recv_calls,compared
            phase,sender,receiver,n,seed=plan;payload=data(seed,n)
            need(endpoints[sender].send(payload)==n,"exact_stream_send");sends+=1
            row=ready(endpoints);need(row==[receiver],"only_intended_receiver_ready");data_rows.append(row)
            got=bytearray()
            while len(got)<n:
                chunk=endpoints[receiver].recv(n-len(got))
                need(bool(chunk),"no_premature_eof");recv_calls+=1;got.extend(chunk)
            need(bytes(got)==payload,"exact_stream_bytes")
            receive_messages+=1;compared+=len(got);messages.append([phase,sender,receiver,len(got),sha(got)])
            row=ready(endpoints);need(row==[],"queues_drained");data_rows.append(row)
            need([identity(s) for s in endpoints]==ids,"unchanged_connection_identity")
        r["stage"]="before_listener_close"
        for plan in MESSAGES[:3]: exchange(plan)
        retire(left);actions.append(["close",0])
        retire(alias);actions.append(["close",1])
        r["stage"]="after_listener_close"
        for i in range(3):
            check_name(clients[i].getsockname(),client_names[i]);check_name(clients[i].getpeername(),server_name)
            check_name(accepted[i].getsockname(),server_name);check_name(accepted[i].getpeername(),client_names[i])
        for plan in MESSAGES[3:]: exchange(plan)
        need(actions==ref["expectedActions"] and listener_rows==ref["expectedListenerRows"] and accepted_order==ref["expectedAcceptedOrder"]
            and messages==ref["expectedMessages"] and data_rows==ref["expectedDataReadiness"] and option_rows==ref["expectedAcceptConnRows"],"exact_observation")
        need([options,names,connects,accepts,sends,receive_messages,compared]==[10,32,3,3,6,6,194] and 6<=recv_calls<=194,"exact_accounting")
        r.update(listenerAliasVerified=True,acceptConnStateVerified=True,queuedAcceptOrderVerified=True,ownedEndpointNamesVerified=True,
            exactBidirectionalStreamsVerified=True,connectionIsolationVerified=True,acceptedSurvivalAfterListenerCloseVerified=True,
            nonblockingAndCloexecVerified=True)
        r["stage"]="cleanup"
    except Blocked as ex: r["failureCategory"]=str(ex)
    except OSError as ex: r.update(failureCategory="owned_listener_os_error",errno=ex.errno)
    finally:
        for s in reversed(owned):
            if s.fileno()>=0:
                try: s.close();r["closedSockets"]+=1
                except OSError: r["cleanupError"]=True
        if temp is not None:
            try: temp.cleanup();r["temporaryDirectoryRetired"]=not root.exists()
            except OSError: r["cleanupError"]=True
        r["allOwnedObjectsRetired"]=not r["cleanupError"] and r["closedSockets"]==8 and r["temporaryDirectoryRetired"]
    r.update(observedActions=actions,observedListenerRows=listener_rows,observedAcceptedOrder=accepted_order,
        observedMessages=messages,observedDataReadiness=data_rows,observedAcceptConnRows=option_rows,
        optionReads=options,nameChecks=names,connectCalls=connects,acceptCalls=accepts,sendCalls=sends,receiveMessages=receive_messages,
        receiveCalls=recv_calls,comparedBytes=compared,listenerPollViews=len(listener_rows)*2,dataPollViews=len(data_rows)*6)
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_unix_listener_oracle_pass",hostUnixListenerVerified=True)
    return r
if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test": self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostUnixListenerVerified"] else 1)
    else: sys.exit(2)
