#!/usr/bin/env python3
"""Positive owned POSIX message queue priority, FIFO and unlink lifetime."""
import ctypes as C
import fcntl
import hashlib
import json
import os
import platform
import sys
import uuid
from pathlib import Path

# length, priority, deterministic seed. Every message is smaller than 64 bytes.
MESSAGES=[(11,1,17),(17,3,41),(23,3,67),(29,0,89),(31,2,113),(37,3,149)]
# s=send, r=receive expected slot, u=unlink name (while both descriptors remain).
PLAN=[["s",0],["s",1],["s",2],["s",3],["r",1],["r",2],["u",0],["s",4],["s",5],["r",5],["r",4],["r",0],["r",3]]
CAPACITY=5
SIZE=64
GUARD=165
class Attr(C.Structure):
    _fields_=[("flags",C.c_long),("maxmsg",C.c_long),("msgsize",C.c_long),("curmsgs",C.c_long),("reserved",C.c_long*4)]
class Blocked(Exception):pass
def need(ok,reason):
    if not ok:raise Blocked(reason)
def data(seed,n):return bytes((seed+31*i)%251+1 for i in range(n))
def sha(b):return hashlib.sha256(b).hexdigest()
def message(i):
    n,p,seed=MESSAGES[i];return data(seed,n),p
def row(i):
    payload,p=message(i);return [i,p,len(payload),sha(payload)]
def reference():
    queue=[];depths=[0];recv=[];sent=[];unlinked=False
    for op,i in PLAN:
        if op=="s":
            need(len(queue)<CAPACITY and i not in sent,"valid_send");queue.append(i);sent.append(i)
        elif op=="r":
            need(bool(queue),"valid_receive")
            k=max(range(len(queue)),key=lambda j:MESSAGES[queue[j]][1])
            actual=queue.pop(k);need(actual==i,"priority_fifo_plan");recv.append(actual)
        else:
            need(op=="u" and not unlinked and len(queue)>0,"valid_unlink");unlinked=True
        depths.append(len(queue))
    total=sum(MESSAGES[i][0] for i in recv)
    return dict(expectedPlan=PLAN,expectedDepths=depths,expectedSentRows=[row(i) for i in sent],
        expectedReceiveRows=[row(i) for i in recv],expectedReceiveOrder=recv,
        expectedSendCalls=len(sent),expectedReceiveCalls=len(recv),expectedSnapshots=len(depths),
        expectedAttributeViews=2*len(depths),expectedComparedBytes=total,expectedGuardBytes=SIZE*len(recv)-total,
        expectedUnlinkCalls=1,expectedPostUnlinkSends=2,expectedPostUnlinkReceives=4,expectedClosedDescriptors=2)
def self_test():
    r=reference()
    need(r["expectedReceiveOrder"]==[1,2,5,4,0,3],"exact_receive_order")
    need(r["expectedDepths"]==[0,1,2,3,4,3,2,2,3,4,3,2,1,0],"depths")
    need(r["expectedSendCalls"]==6 and r["expectedReceiveCalls"]==6,"call_counts")
    need(r["expectedSnapshots"]==14 and r["expectedAttributeViews"]==28,"view_counts")
    need(r["expectedComparedBytes"]==148 and r["expectedGuardBytes"]==236,"byte_counts")
    need(len({row(i)[3] for i in range(6)})==6,"distinct_payloads")
    need(all(0<n<SIZE and 0<=p<=3 for n,p,_ in MESSAGES),"valid_message_bounds")
    need(max(r["expectedDepths"])==4<CAPACITY,"never_full")
    need(MESSAGES[1][1]==MESSAGES[2][1]==3 and r["expectedReceiveOrder"][:2]==[1,2],"fifo_equal_priority")
    need(r["expectedUnlinkCalls"]==1 and r["expectedPostUnlinkSends"]==2 and r["expectedPostUnlinkReceives"]==4,"unlink_partition")
    need(r["expectedClosedDescriptors"]==2 and r["expectedDepths"][-1]==0,"retirement")
    need(CAPACITY==5 and SIZE==64,"bounded_attributes")
    print(json.dumps(dict(r,oracleSelfTestPassed=True,fixtureAssertions=12,hostMessageQueueExecuted=False),sort_keys=True))
def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_message_queue",run=os.environ.get("GITHUB_RUN_ID","local"),
        sourceRevision=os.environ.get("GITHUB_SHA","local"),hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,
        hostMessageQueueVerified=False,androidMessageQueueExecuted=False,emulatorExecuted=False,guestBootObserved=False,
        nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,historicalRootCauseVerified=False,
        externalNetworkUsed=False,privateAssetsUsed=False,permissionsChanged=False,packageInstallAttempted=False,sdkProvisionAttempted=False,
        concurrentMutationTested=False,deniedOperationsTested=False,timingPerformanceVerified=False,rawNamesRetained=False,
        rawDescriptorsRetained=False,rawPayloadRetained=False,systemQueueLimitsChanged=False,blockingBehaviorTested=False,
        cleanupError=False,allOwnedObjectsRetired=False,stage="admission",outcome="host_message_queue_blocked")
    owned=[];name=None;linked=False;unlink=None;close=None
    depths=[];sent=[];received=[];observed_plan=[];send_calls=receive_calls=views=compared=guards=unlinks=post_s=post_r=closed=0
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"] and C.sizeof(Attr)==64,"host_scope")
        libc=C.CDLL(None,use_errno=True)
        def bind(name,args):
            f=getattr(libc,name);f.argtypes=args;f.restype=C.c_int;return f
        mq_open=bind("mq_open",[C.c_char_p,C.c_int])
        close=bind("mq_close",[C.c_int]);unlink=bind("mq_unlink",[C.c_char_p])
        getattrq=bind("mq_getattr",[C.c_int,C.POINTER(Attr)])
        send=bind("mq_send",[C.c_int,C.c_void_p,C.c_size_t,C.c_uint])
        receive=libc.mq_receive;receive.argtypes=[C.c_int,C.c_void_p,C.c_size_t,C.POINTER(C.c_uint)];receive.restype=C.c_ssize_t
        def positive(value):
            if value<0:raise OSError(C.get_errno(),"owned queue call")
            return value
        ref=reference();r["stage"]="owned_setup"
        name=("/black-mq-"+uuid.uuid4().hex).encode()
        a=Attr();a.maxmsg=CAPACITY;a.msgsize=SIZE
        tx=positive(mq_open(name,os.O_CREAT|os.O_EXCL|os.O_WRONLY|os.O_NONBLOCK|os.O_CLOEXEC,C.c_uint(0o600),C.byref(a)))
        linked=True;owned.append(tx)
        rx=positive(mq_open(name,os.O_RDONLY|os.O_NONBLOCK|os.O_CLOEXEC));owned.append(rx)
        need(tx!=rx,"distinct_descriptors")
        def snapshot(depth):
            nonlocal views
            for fd in owned:
                got=Attr();need(positive(getattrq(fd,C.byref(got)))==0,"getattr")
                views+=1
                need((got.flags,got.maxmsg,got.msgsize,got.curmsgs)==(os.O_NONBLOCK,CAPACITY,SIZE,depth),"exact_attributes")
                need(fcntl.fcntl(fd,fcntl.F_GETFD)&fcntl.FD_CLOEXEC,"cloexec")
            depths.append(depth)
        snapshot(0)
        for step,(op,i) in enumerate(PLAN):
            r["stage"]="operation_"+str(step)
            if op=="s":
                payload,priority=message(i)
                buf=C.create_string_buffer(payload)
                need(positive(send(tx,buf,len(payload),priority))==0,"send")
                send_calls+=1;post_s+=int(not linked);sent.append(row(i))
            elif op=="r":
                payload,priority=message(i)
                buf=(C.c_ubyte*SIZE)(*([GUARD]*SIZE));p=C.c_uint(0)
                n=positive(receive(rx,buf,SIZE,C.byref(p)))
                need(n==len(payload) and p.value==priority,"exact_length_priority")
                actual=bytes(buf)
                need(actual[:n]==payload and actual[n:]==bytes([GUARD])*(SIZE-n),"exact_payload_guard")
                received.append([i,p.value,n,sha(actual[:n])]);receive_calls+=1;post_r+=int(not linked);compared+=n;guards+=SIZE-n
            else:
                need(linked and positive(unlink(name))==0,"unlink_owned")
                linked=False;unlinks+=1
            observed_plan.append([op,i]);snapshot(ref["expectedDepths"][step+1])
        need(sent==ref["expectedSentRows"] and received==ref["expectedReceiveRows"] and depths==ref["expectedDepths"] and observed_plan==PLAN,"exact_observation")
        need([send_calls,receive_calls,views,compared,guards,unlinks,post_s,post_r]==[6,6,28,148,236,1,2,4],"exact_accounting")
        r.update(exactPriorityOrderVerified=True,equalPriorityFifoVerified=True,exactQueueDepthsVerified=True,exactPayloadsVerified=True,
            untouchedReceiveTailsVerified=True,postUnlinkLifetimeVerified=True,unchangedQueueAttributesVerified=True)
        r["stage"]="cleanup"
    except Blocked as ex:r["failureCategory"]=str(ex)
    except (OSError,AttributeError,ValueError) as ex:r.update(failureCategory="owned_message_queue_api_error",errno=getattr(ex,"errno",None))
    finally:
        if linked and unlink is not None:
            if unlink(name)==0:linked=False
            else:r["cleanupError"]=True
        for fd in reversed(owned):
            if close(fd)==0:closed+=1
            else:r["cleanupError"]=True
        r["allOwnedObjectsRetired"]=not linked and closed==2 and not r["cleanupError"]
    r.update(observedPlan=observed_plan,observedDepths=depths,observedSentRows=sent,observedReceiveRows=received,
        observedReceiveOrder=[x[0] for x in received],sendCalls=send_calls,receiveCalls=receive_calls,snapshots=len(depths),
        attributeViews=views,comparedBytes=compared,guardBytes=guards,unlinkCalls=unlinks,postUnlinkSends=post_s,postUnlinkReceives=post_r,closedDescriptors=closed)
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_message_queue_oracle_pass",hostMessageQueueVerified=True)
    return r
if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test":self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostMessageQueueVerified"] else 1)
    else:sys.exit(2)
