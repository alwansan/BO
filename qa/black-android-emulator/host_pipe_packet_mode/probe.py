#!/usr/bin/env python3
"""Owned Linux ordinary versus packet-mode pipe read boundaries."""
import errno
import fcntl
import hashlib
import json
import os
from pathlib import Path
import platform
import select
import sys

OPS=[["initial"],["write",47],["write",31],["read",19],["read",64],["write",23],["read",64],["close_writers"]]
READ_LENGTHS=[[19,19],[59,31],[23,23]]
POLL_MASKS=[[0,0],[1,1],[1,1],[1,1],[0,0],[1,1],[0,0],[16,16]]
QUEUE_LENGTHS=[[0,0],[47,47],[78,78],[59,31],[0,0],[23,23],[0,0],[0,0]]
WRITES=[47,31,23]
SEEDS=[17,59,113]
COMPARED=174
DISCARDED=28

class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok:
        raise Blocked(reason)

def payload(index,n):
    return bytes((SEEDS[index]+31*i)%251+1 for i in range(n))

def digest(data):
    return hashlib.sha256(data).hexdigest()

def model():
    stream=bytearray();packets=[];reads=[];queues=[];masks=[]
    writes=[];discarded=0
    for op in OPS:
        k=op[0]
        if k=="write":
            data=payload(len(writes),op[1]);writes.append(len(data))
            stream.extend(data);packets.append(data)
        elif k=="read":
            n=op[1];packet=packets.pop(0)
            pair=[bytes(stream[:n]),packet[:n]]
            del stream[:n];reads.append(pair)
            discarded+=len(packet)-len(pair[1])
        queues.append([len(stream),sum(map(len,packets))])
        masks.append([16,16] if k=="close_writers" else [int(bool(stream)),int(bool(packets))])
    return reads,queues,masks,writes,discarded

def hashes(reads):
    return [[digest(data) for data in pair] for pair in reads]

def matches(lengths,digests,masks,compared,empty,eofs):
    return (lengths==READ_LENGTHS and digests==hashes(model()[0]) and
            masks==POLL_MASKS and compared==COMPARED and empty==6 and eofs==2)

def self_test():
    reads,queues,masks,writes,discarded=model()
    lengths=[[len(x) for x in pair] for pair in reads]
    digests=hashes(reads)
    assert lengths==READ_LENGTHS
    assert queues==QUEUE_LENGTHS
    assert masks==POLL_MASKS
    assert writes==WRITES
    assert len(OPS)==len(queues)==len(masks)==8
    assert sum(writes)==101
    assert sum(x[0] for x in lengths)==101
    assert sum(x[1] for x in lengths)==73
    assert sum(map(sum,lengths))==COMPARED
    assert discarded==DISCARDED==101-73
    assert reads[1][0]==payload(0,47)[19:]+payload(1,31) and reads[1][1]==payload(1,31)
    assert matches(lengths,digests,masks,COMPARED,6,2)
    assert not matches(lengths,digests,masks,COMPARED-1,6,2)
    assert not matches(lengths,digests,masks,COMPARED,5,2)
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":14,
        "hostPipePacketModeExecuted":False,"expectedOperations":OPS,
        "expectedReadLengths":lengths,"expectedReadSha256":digests,
        "expectedPollMasks":masks,"expectedModelQueueLengths":queues,
        "expectedWritesPerPipe":writes,"expectedComparedBytes":COMPARED,
        "expectedDiscardedReferenceBytes":DISCARDED,"expectedEmptyChecks":6,
        "expectedEofChecks":2,"expectedClosedDescriptors":4},sort_keys=True))

def execute():
    scope={"schema":1,"evidenceKind":"host_linux_owned_pipe_packet_mode",
        "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
        "hostMachine":platform.machine(),"nonRoot":os.geteuid()!=0,
        "hostPipePacketModeVerified":False,"androidPipePacketModeExecuted":False,
        "emulatorExecuted":False,"guestBootObserved":False,"nativeArm64Verified":False,
        "physicalPhonePairVerified":False,"sharedGameplayVerified":False,
        "historicalRootCauseVerified":False,"externalNetworkUsed":False,"privateAssetsUsed":False,
        "permissionsChanged":False,"packageInstallAttempted":False,"sdkProvisionAttempted":False,
        "capacityChanged":False,"concurrentWritersTested":False,"largeWriteSplittingTested":False,
        "packetModeToggleTested":False,"timingPerformanceVerified":False,
        "rawDescriptorsRetained":False,"rawPayloadRetained":False,"cleanupError":False,
        "allOwnedObjectsRetired":False,"closedDescriptors":0,"retiredPollRegistrations":0,
        "stage":"admission","outcome":"host_pipe_packet_mode_blocked"}
    owned=[];registered=[];poller=None
    observed_lengths=[];digests=[];masks=[];writes=[];compared=0;empty=0;eofs=0
    expected_reads=model()[0]
    def close(fd):
        owned.remove(fd)
        try:
            os.close(fd);scope["closedDescriptors"]+=1
        except OSError:
            scope["cleanupError"]=True;raise
    def observe(step):
        got=poller.poll(0)
        need(len(got)==len(dict(got)) and all(fd in readers for fd,_ in got),"poll_entries")
        by_fd=dict(got);row=[by_fd.get(fd,0) for fd in readers]
        need(row==POLL_MASKS[step],"poll_mask")
        masks.append(row)
    def check_empty(fd):
        nonlocal empty
        try:
            os.read(fd,1)
        except BlockingIOError as ex:
            need(ex.errno in (errno.EAGAIN,errno.EWOULDBLOCK),"empty_errno")
            empty+=1
        else:
            raise Blocked("unexpected_empty_read")
    try:
        need(platform.system()=="Linux" and scope["hostMachine"]=="x86_64" and scope["nonRoot"],"unsupported_host_scope")
        need(all(hasattr(os,n) for n in ["O_DIRECT","pipe2","O_NONBLOCK","O_CLOEXEC"]) and
             hasattr(fcntl,"F_GETPIPE_SZ"),"packet_api_unavailable")
        page=os.sysconf("SC_PAGE_SIZE")
        need(page==4096,"unsupported_page_size")
        scope["stage"]="owned_setup"
        pairs=[]
        for flag in (0,os.O_DIRECT):
            pair=os.pipe2(os.O_NONBLOCK|os.O_CLOEXEC|flag)
            owned.extend(pair);pairs.append(pair)
        readers=[p[0] for p in pairs];writers=[p[1] for p in pairs]
        need(len(set(owned))==4 and all(not os.get_inheritable(fd) and not os.get_blocking(fd) for fd in owned),"descriptor_flags")
        need([bool(fcntl.fcntl(fd,fcntl.F_GETFL)&os.O_DIRECT) for fd in writers]==[False,True],"packet_writer_flags")
        capacities=[fcntl.fcntl(fd,fcntl.F_GETPIPE_SZ) for fd in writers]
        pipe_buf=[os.fpathconf(fd,"PC_PIPE_BUF") for fd in writers]
        need(all(2*page<=v<=256*page for v in capacities) and all(v>=max(WRITES) for v in pipe_buf),"bounded_pipe_capacity")
        poller=select.poll()
        for fd in readers:
            poller.register(fd,select.POLLIN);registered.append(fd)
        for step,op in enumerate(OPS):
            k=op[0];scope["stage"]="step_"+str(step)+"_"+k
            if k=="write":
                data=payload(len(writes),op[1])
                for fd in writers:
                    need(os.write(fd,data)==len(data),"short_write")
                writes.append(len(data))
            elif k=="read":
                wanted=expected_reads[len(observed_lengths)]
                actual=[os.read(fd,op[1]) for fd in readers]
                need(actual==wanted,"packet_stream_readback")
                observed_lengths.append([len(x) for x in actual])
                digests.append([digest(x) for x in actual])
                compared+=sum(map(len,actual))
            elif k=="close_writers":
                for fd in writers:
                    need(fcntl.fcntl(fd,fcntl.F_GETPIPE_SZ)==capacities[writers.index(fd)],"capacity_changed")
                    close(fd)
            observe(step)
            if step in (0,4,6):
                for fd in readers:
                    check_empty(fd)
            if k=="close_writers":
                for fd in readers:
                    need(os.read(fd,1)==b"","final_eof")
                    eofs+=1
        need(matches(observed_lengths,digests,masks,compared,empty,eofs) and writes==WRITES,"exact_accounting")
        stream_bytes=sum(x[0] for x in observed_lengths)
        packet_bytes=sum(x[1] for x in observed_lengths)
        scope.update({"observedOperations":OPS,"observedReadLengths":observed_lengths,
            "observedReadSha256":digests,"observedPollMasks":masks,"observedWritesPerPipe":writes,
            "pageSize":page,"pipeCapacities":capacities,"pipeBuf":pipe_buf,
            "writtenBytesPerPipe":sum(writes),"streamComparedBytes":stream_bytes,
            "packetComparedBytes":packet_bytes,"comparedBytes":compared,
            "discardedReferenceBytes":sum(writes)-packet_bytes,"emptyChecks":empty,"eofChecks":eofs,
            "ordinaryStreamRetentionVerified":True,"packetShortReadDiscardVerified":True,
            "nextPacketBoundaryVerified":True,"freshPacketRecoveryVerified":True,
            "packetWriterFlagsVerified":True,"cloexecVerified":True,"unchangedCapacityVerified":True})
        scope["stage"]="cleanup"
    except Blocked as ex:
        scope["failureCategory"]=str(ex)
    except OSError as ex:
        scope["failureCategory"]="owned_pipe_api_error";scope["errno"]=ex.errno
    finally:
        for fd in reversed(registered):
            try:
                poller.unregister(fd);scope["retiredPollRegistrations"]+=1
            except (KeyError,OSError,ValueError):
                scope["cleanupError"]=True
        for fd in reversed(owned[:]):
            try:
                close(fd)
            except OSError:
                scope["cleanupError"]=True
        scope["allOwnedObjectsRetired"]=(scope["closedDescriptors"]==4 and
            scope["retiredPollRegistrations"]==2 and not scope["cleanupError"])
    if scope["stage"]=="cleanup" and scope["allOwnedObjectsRetired"]:
        scope.update(stage="complete",outcome="host_pipe_packet_mode_oracle_pass",hostPipePacketModeVerified=True)
    return scope

if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test":
        self_test()
    elif len(sys.argv)==2:
        result=execute()
        path=Path(sys.argv[1]);path.parent.mkdir(parents=True,exist_ok=True)
        data=json.dumps(result,sort_keys=True,indent=2)+"\n"
        path.write_text(data);print(data,end="")
        sys.exit(0 if result["hostPipePacketModeVerified"] else 1)
    else:
        sys.exit(2)
