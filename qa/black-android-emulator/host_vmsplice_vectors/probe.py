#!/usr/bin/env python3
"""Owned Linux vmsplice vector ordering and source lifetime."""
import ctypes
import errno
import fcntl
import hashlib
import json
import mmap
import os
from pathlib import Path
import platform
import select
import sys

PAGE=4096
VECTORS=[[[0,113,47],[1,211,73]],[[1,19,31],[0,601,59]]]
READ_REQUESTS=[[19,53,64],[37,64]]
READ_LENGTHS=[[19,53,48],[37,53]]
POLL_MASKS=[0,1,1,1,0,1,1,0,16]
MODEL_QUEUE=[0,120,101,48,0,90,53,0,0]
COUNTS=[120,90]
COMPARED=210
SOURCE_COMPARED=3*2*PAGE
SPLICE_F_NONBLOCK=2

class Iovec(ctypes.Structure):
    _fields_=[("iov_base",ctypes.c_void_p),("iov_len",ctypes.c_size_t)]

class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok:
        raise Blocked(reason)

def payload(seed,n):
    return bytes((seed+31*i)%251+1 for i in range(n))

def digest(data):
    return hashlib.sha256(data).hexdigest()

def reference_pages():
    return [payload(seed,PAGE) for seed in (17,59)]

def model():
    pages=reference_pages()
    lengths=[];hashes=[];masks=[0];queue_lengths=[0];counts=[]
    for vec,requests in zip(VECTORS,READ_REQUESTS):
        queue=b"".join(pages[i][off:off+n] for i,off,n in vec)
        counts.append(len(queue));masks.append(1);queue_lengths.append(len(queue))
        row=[];digests=[]
        for n in requests:
            result,queue=queue[:n],queue[n:]
            row.append(len(result));digests.append(digest(result))
            masks.append(int(bool(queue)));queue_lengths.append(len(queue))
        assert not queue
        lengths.append(row);hashes.append(digests)
    masks.append(16);queue_lengths.append(0)
    return lengths,hashes,masks,queue_lengths,counts

def matches(lengths,hashes,masks,counts,compared,source_compared,empty,eof):
    expected=model()
    return (lengths==expected[0] and hashes==expected[1] and masks==expected[2]
            and counts==expected[4] and compared==COMPARED and
            source_compared==SOURCE_COMPARED and empty==3 and eof==1)

def self_test():
    lengths,hashes,masks,queues,counts=model()
    assert ctypes.sizeof(Iovec)==16
    assert len(VECTORS)==len(READ_REQUESTS)==2
    assert all(len(x)==2 for x in VECTORS)
    assert all(0<=i<2 and 0<=off<off+n<=PAGE for row in VECTORS for i,off,n in row)
    assert all(len({v[0] for v in row})==2 for row in VECTORS)
    assert lengths==READ_LENGTHS
    assert masks==POLL_MASKS and queues==MODEL_QUEUE
    assert counts==COUNTS
    assert sum(map(sum,lengths))==sum(counts)==COMPARED
    assert SOURCE_COMPARED==24576
    assert len(masks)==9 and sum(map(len,lengths))==5
    assert matches(lengths,hashes,masks,counts,COMPARED,SOURCE_COMPARED,3,1)
    assert not matches(lengths,hashes,masks,counts,COMPARED-1,SOURCE_COMPARED,3,1)
    assert not matches(lengths,hashes,masks,counts,COMPARED,SOURCE_COMPARED,2,1)
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":14,
        "hostVmspliceVectorsExecuted":False,"expectedVectors":VECTORS,
        "expectedReadRequests":READ_REQUESTS,"expectedReadLengths":lengths,
        "expectedReadSha256":hashes,"expectedPollMasks":masks,
        "expectedModelQueueLengths":queues,"expectedTransferCounts":counts,
        "expectedComparedBytes":COMPARED,"expectedSourceComparedBytes":SOURCE_COMPARED,
        "expectedSourceSha256":[digest(x) for x in reference_pages()],
        "expectedEmptyChecks":3,"expectedEofChecks":1,"expectedClosedDescriptors":2,
        "expectedClosedMappings":2},sort_keys=True))

def execute():
    scope={"schema":1,"evidenceKind":"host_linux_owned_vmsplice_vectors",
        "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
        "hostMachine":platform.machine(),"nonRoot":os.geteuid()!=0,
        "hostVmspliceVectorsVerified":False,"androidVmspliceVectorsExecuted":False,
        "emulatorExecuted":False,"guestBootObserved":False,"nativeArm64Verified":False,
        "physicalPhonePairVerified":False,"sharedGameplayVerified":False,
        "historicalRootCauseVerified":False,"externalNetworkUsed":False,"privateAssetsUsed":False,
        "permissionsChanged":False,"packageInstallAttempted":False,"sdkProvisionAttempted":False,
        "capacityChanged":False,"giftFlagUsed":False,"physicalZeroCopyVerified":False,
        "sourceMutationWhileQueuedTested":False,"concurrentWritersTested":False,
        "timingPerformanceVerified":False,"rawDescriptorsRetained":False,"rawAddressesRetained":False,
        "rawPayloadRetained":False,"cleanupError":False,"allOwnedObjectsRetired":False,
        "closedDescriptors":0,"closedMappings":0,"retiredPollRegistrations":0,
        "stage":"admission","outcome":"host_vmsplice_vectors_blocked"}
    owned=[];maps=[];poller=None;registered=False
    lengths=[];digests=[];masks=[];counts=[];source_hashes=[]
    compared=0;source_compared=0;empty=0;eof=0
    pages=reference_pages()
    def close(fd):
        owned.remove(fd)
        try:
            os.close(fd);scope["closedDescriptors"]+=1
        except OSError:
            scope["cleanupError"]=True;raise
    def observe():
        got=poller.poll(0)
        need(not got or (len(got)==1 and got[0][0]==reader),"poll_entries")
        mask=got[0][1] if got else 0
        need(mask==POLL_MASKS[len(masks)],"poll_mask")
        masks.append(mask)
    def check_empty():
        nonlocal empty
        try:
            os.read(reader,1)
        except BlockingIOError as ex:
            need(ex.errno in (errno.EAGAIN,errno.EWOULDBLOCK),"empty_errno")
            empty+=1
        else:
            raise Blocked("unexpected_data")
    def source_check():
        nonlocal source_compared
        observed=[obj[:] for obj in maps]
        need(observed==pages,"source_image")
        source_compared+=sum(map(len,observed))
        source_hashes.append([digest(x) for x in observed])
    try:
        need(platform.system()=="Linux" and scope["hostMachine"]=="x86_64" and scope["nonRoot"],"unsupported_host_scope")
        need(sys.byteorder=="little" and ctypes.sizeof(ctypes.c_void_p)==8 and
             ctypes.sizeof(Iovec)==16 and Iovec.iov_len.offset==8,"unsupported_abi")
        need(mmap.PAGESIZE==PAGE and os.sysconf("SC_PAGE_SIZE")==PAGE,"unsupported_page_size")
        libc=ctypes.CDLL(None,use_errno=True)
        need(hasattr(libc,"vmsplice") and hasattr(fcntl,"F_GETPIPE_SZ"),"vmsplice_unavailable")
        vmsplice=libc.vmsplice
        vmsplice.argtypes=[ctypes.c_int,ctypes.POINTER(Iovec),ctypes.c_ulong,ctypes.c_uint]
        vmsplice.restype=ctypes.c_ssize_t
        scope["stage"]="owned_setup"
        reader,writer=os.pipe2(os.O_NONBLOCK|os.O_CLOEXEC);owned.extend([reader,writer])
        need(all(not os.get_inheritable(fd) and not os.get_blocking(fd) for fd in owned),"descriptor_flags")
        capacity=fcntl.fcntl(writer,fcntl.F_GETPIPE_SZ)
        need(2*PAGE<=capacity<=256*PAGE,"bounded_pipe_capacity")
        for data in pages:
            obj=mmap.mmap(-1,PAGE,flags=mmap.MAP_PRIVATE|mmap.MAP_ANONYMOUS,
                          prot=mmap.PROT_READ|mmap.PROT_WRITE)
            maps.append(obj);obj[:]=data
        addresses=[ctypes.addressof(ctypes.c_char.from_buffer(obj)) for obj in maps]
        need(len(set(addresses))==2 and all(addr%PAGE==0 for addr in addresses),"aligned_owned_pages")
        poller=select.poll();poller.register(reader,select.POLLIN);registered=True
        observe();check_empty();source_check()
        for phase,(vec,requests) in enumerate(zip(VECTORS,READ_REQUESTS)):
            scope["stage"]="transfer_"+str(phase)
            # No SPLICE_F_GIFT and no writes/unmapping while bytes are queued.
            iov=(Iovec*len(vec))(*[Iovec(addresses[i]+off,n) for i,off,n in vec])
            result=vmsplice(writer,iov,len(vec),SPLICE_F_NONBLOCK)
            if result<0:
                raise OSError(ctypes.get_errno(),"vmsplice")
            need(result==COUNTS[phase],"short_transfer")
            counts.append(result);observe()
            queue=b"".join(pages[i][off:off+n] for i,off,n in vec)
            row=[];hrow=[]
            for request in requests:
                wanted,queue=queue[:request],queue[request:]
                data=os.read(reader,request)
                need(data==wanted,"ordered_pipe_readback")
                row.append(len(data));hrow.append(digest(data));compared+=len(data)
                observe()
            need(not queue,"reference_queue_not_empty")
            lengths.append(row);digests.append(hrow)
            check_empty();source_check()
        scope["stage"]="writer_close"
        need(fcntl.fcntl(writer,fcntl.F_GETPIPE_SZ)==capacity,"capacity_changed")
        close(writer);observe()
        need(os.read(reader,1)==b"","final_eof");eof+=1
        need(matches(lengths,digests,masks,counts,compared,source_compared,empty,eof),"exact_accounting")
        scope.update({"observedVectors":VECTORS,"observedReadRequests":READ_REQUESTS,
            "observedReadLengths":lengths,"observedReadSha256":digests,"observedPollMasks":masks,
            "observedTransferCounts":counts,"observedSourceSha256":source_hashes,
            "comparedBytes":compared,"sourceComparedBytes":source_compared,"pageSize":PAGE,
            "pipeCapacity":capacity,"emptyChecks":empty,"eofChecks":eof,"vmspliceCalls":len(counts),
            "orderedVectorReadbackVerified":True,"sourceImagePreservedVerified":True,
            "secondTransferAfterDrainVerified":True,"cloexecVerified":True,"unchangedCapacityVerified":True})
        scope["stage"]="cleanup"
    except Blocked as ex:
        scope["failureCategory"]=str(ex)
    except OSError as ex:
        scope["failureCategory"]="owned_vmsplice_api_error";scope["errno"]=ex.errno
    finally:
        if registered:
            try:
                poller.unregister(reader);scope["retiredPollRegistrations"]=1
            except (KeyError,OSError,ValueError):
                scope["cleanupError"]=True
        # Retire both pipe endpoints before unmapping even on partial failure.
        for fd in reversed(owned[:]):
            try:
                close(fd)
            except OSError:
                scope["cleanupError"]=True
        for obj in reversed(maps):
            try:
                obj.close();scope["closedMappings"]+=1
            except (OSError,BufferError):
                scope["cleanupError"]=True
        scope["allOwnedObjectsRetired"]=(scope["closedDescriptors"]==2 and
            scope["closedMappings"]==2 and scope["retiredPollRegistrations"]==1 and
            not scope["cleanupError"])
    if scope["stage"]=="cleanup" and scope["allOwnedObjectsRetired"]:
        scope.update(stage="complete",outcome="host_vmsplice_vectors_oracle_pass",hostVmspliceVectorsVerified=True)
    return scope

if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test":
        self_test()
    elif len(sys.argv)==2:
        result=execute()
        path=Path(sys.argv[1]);path.parent.mkdir(parents=True,exist_ok=True)
        data=json.dumps(result,sort_keys=True,indent=2)+"\n"
        path.write_text(data);print(data,end="")
        sys.exit(0 if result["hostVmspliceVectorsVerified"] else 1)
    else:
        sys.exit(2)
