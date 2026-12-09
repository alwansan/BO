#!/usr/bin/env python3
"""Owned nonblocking Linux pipe capacity and page-slot backpressure."""
import array
import errno
import fcntl
import hashlib
import json
import os
from pathlib import Path
import platform
import select
import sys
import termios

PAGE=4096
FIRST=17
BLOCKED_WRITES=[29,61]
# Rows: unread byte count, reader status (0 idle,1 IN,2 HUP),
# writer status (0 idle,1 OUT,-1 retired).
class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok:raise Blocked(reason)

def payload(i):
    return bytes((31*j+73*i+17)%251+1 for j in range(PAGE))

def digest(data):
    return hashlib.sha256(data).hexdigest()

def reference(n):
    c=n*PAGE
    return [[0,0,1],[c,1,0],[c-FIRST,1,0],[c-PAGE,1,1],[c,1,0],[0,0,1],[0,2,-1]]

def model(n):
    # Separate model of occupied page-sized slots; no kernel calls.
    remaining=[]
    live=True
    rows=[]
    def snap():
        unread=sum(remaining)
        rows.append([unread,1 if unread else (0 if live else 2),int(len(remaining)<n) if live else -1])
    snap()
    remaining.extend([PAGE]*n);snap()
    remaining[0]-=FIRST;snap()
    remaining.pop(0);snap()
    remaining.append(PAGE);snap()
    remaining.clear();snap()
    live=False;snap()
    return rows

def expected_read_lengths(n):
    return [FIRST,PAGE-FIRST]+[PAGE]*n

def expected_image(n):
    return b"".join(payload(i) for i in range(n+1))

def matches(n,rows,lengths,data,failed,empty,eof):
    return rows==reference(n) and lengths==expected_read_lengths(n) and data==expected_image(n) and failed==BLOCKED_WRITES and empty==2 and eof==1

def self_test():
    assert all(model(n)==reference(n) for n in (2,16,256))
    assert all(sum(expected_read_lengths(n))==(n+1)*PAGE for n in (2,16,256))
    assert all(len(expected_read_lengths(n))==n+2 for n in (2,16,256))
    assert all(len(expected_image(n))==(n+1)*PAGE for n in (2,16,256))
    assert len(payload(0))==PAGE and payload(0)!=payload(1)
    assert all(0<x<=PAGE for x in BLOCKED_WRITES)
    n=2;rows=reference(n);lengths=expected_read_lengths(n);data=expected_image(n)
    assert rows[2]==[8175,1,0] and rows[3]==[4096,1,1]
    assert rows[-2:]==[[0,0,1],[0,2,-1]]
    assert lengths==[17,4079,4096,4096]
    assert matches(n,rows,lengths,data,BLOCKED_WRITES,2,1)
    assert not matches(n,rows[:2]+[[8175,1,1]]+rows[3:],lengths,data,BLOCKED_WRITES,2,1)
    assert not matches(n,rows,lengths,data[:-1]+bytes([0]),BLOCKED_WRITES,2,1)
    assert not matches(n,rows,lengths,data,[29],2,1)
    assert not matches(n,rows,lengths,data,BLOCKED_WRITES,2,0)
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":14,"hostPipeBackpressureExecuted":False,
        "referenceCapacities":[2*PAGE,16*PAGE,256*PAGE],
        "referenceRows":[reference(n) for n in (2,16,256)],
        "referenceComparedBytes":[(n+1)*PAGE for n in (2,16,256)],
        "referenceImageSha256":[digest(expected_image(n)) for n in (2,16,256)],
        "expectedBlockedWriteSizes":BLOCKED_WRITES,"expectedEmptyReads":2,"expectedEofReads":1},sort_keys=True))

def execute():
    scope={"schema":1,"evidenceKind":"host_linux_owned_pipe_backpressure",
        "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
        "hostMachine":platform.machine(),"nonRoot":os.geteuid()!=0,"hostPipeBackpressureVerified":False,
        "androidPipeBackpressureExecuted":False,"emulatorExecuted":False,"guestBootObserved":False,
        "nativeArm64Verified":False,"physicalPhonePairVerified":False,"sharedGameplayVerified":False,
        "historicalRootCauseVerified":False,"externalNetworkUsed":False,"privateAssetsUsed":False,
        "permissionsChanged":False,"packageInstallAttempted":False,"sdkProvisionAttempted":False,
        "capacityChanged":False,"concurrentWritersTested":False,"blockingWaitTested":False,
        "partialLargeWriteTested":False,"physicalPageAllocationMeasured":False,"timingPerformanceVerified":False,
        "rawDescriptorsRetained":False,"rawPayloadRetained":False,"cleanupError":False,
        "allOwnedObjectsRetired":False,"closedDescriptors":0,"retiredPollRegistrations":0,
        "stage":"admission","outcome":"host_pipe_backpressure_blocked"}
    owned=[];registered=[];poller=None
    rows=[];read_lengths=[];read_images=[];failed=[];empty=0;eof=0;writes=[]
    writer_live=True
    def unregister(fd):
        try:poller.unregister(fd);scope["retiredPollRegistrations"]+=1
        except (KeyError,OSError,ValueError):scope["cleanupError"]=True
        finally:registered.remove(fd)
    def close_owned(fd):
        try:os.close(fd);scope["closedDescriptors"]+=1
        except OSError:scope["cleanupError"]=True
        finally:owned.remove(fd)
    try:
        need(platform.system()=="Linux" and scope["hostMachine"]=="x86_64" and scope["nonRoot"],"unsupported_host_scope")
        need(os.sysconf("SC_PAGE_SIZE")==PAGE,"unsupported_page_size")
        need(hasattr(os,"pipe2") and hasattr(fcntl,"F_GETPIPE_SZ") and hasattr(termios,"FIONREAD") and array.array("i").itemsize==4,"pipe_query_unavailable")
        scope["stage"]="owned_setup"
        reader,writer=os.pipe2(os.O_CLOEXEC|os.O_NONBLOCK);owned.extend([reader,writer])
        need(all(not os.get_blocking(fd) and not os.get_inheritable(fd) for fd in owned),"pipe_flags")
        capacity=fcntl.fcntl(writer,fcntl.F_GETPIPE_SZ)
        pipe_buf=os.fpathconf(writer,"PC_PIPE_BUF")
        scope.update({"pageSize":PAGE,"initialCapacity":capacity,"pipeBuf":pipe_buf})
        need(capacity%PAGE==0 and 2*PAGE<=capacity<=256*PAGE and pipe_buf==PAGE,"unsupported_pipe_geometry")
        need(fcntl.fcntl(reader,fcntl.F_GETPIPE_SZ)==capacity,"endpoint_capacity_mismatch")
        n=capacity//PAGE
        expected_rows=reference(n)
        poller=select.poll()
        poller.register(reader,select.POLLIN);registered.append(reader)
        poller.register(writer,select.POLLOUT);registered.append(writer)
        def observe():
            pending=array.array("i",[0])
            fcntl.ioctl(reader,termios.FIONREAD,pending,True)
            events=dict(poller.poll(0))
            need(all(fd in registered for fd in events),"unexpected_poll_descriptor")
            rm=events.get(reader,0);wm=events.get(writer,0)
            need(rm in (0,select.POLLIN,select.POLLHUP) and wm in (0,select.POLLOUT),"unexpected_poll_mask")
            row=[pending[0],0 if rm==0 else (1 if rm==select.POLLIN else 2),int(wm==select.POLLOUT) if writer_live else -1]
            need(row==expected_rows[len(rows)],"readiness_or_unread_mismatch")
            rows.append(row)
        def expect_empty():
            nonlocal empty
            try:os.read(reader,1)
            except BlockingIOError as ex:
                need(ex.errno in (errno.EAGAIN,errno.EWOULDBLOCK),"empty_errno");empty+=1
            else:raise Blocked("empty_live_pipe_readable")
        def expect_blocked_write(size):
            try:os.write(writer,bytes([0xf7])*size)
            except BlockingIOError as ex:
                need(ex.errno in (errno.EAGAIN,errno.EWOULDBLOCK),"full_errno");failed.append(size)
            else:raise Blocked("small_write_not_rejected")
        def write_page(index):
            count=os.write(writer,payload(index))
            need(count==PAGE,"short_page_write")
            writes.append(count)
        def read_exact(count,expected):
            data=os.read(reader,count)
            need(len(data)==count and data==expected,"readback_mismatch")
            read_lengths.append(len(data));read_images.append(data)
        observe();expect_empty()
        scope["stage"]="fill_owned_pipe"
        for i in range(n):write_page(i)
        observe();expect_blocked_write(BLOCKED_WRITES[0])
        scope["stage"]="partial_page_drain"
        read_exact(FIRST,payload(0)[:FIRST]);observe();expect_blocked_write(BLOCKED_WRITES[1])
        scope["stage"]="whole_page_slot_retired"
        read_exact(PAGE-FIRST,payload(0)[FIRST:]);observe()
        scope["stage"]="refill_available_slot"
        write_page(n);observe()
        scope["stage"]="drain_in_order"
        for i in range(1,n+1):read_exact(PAGE,payload(i))
        observe();expect_empty()
        final_capacity=fcntl.fcntl(writer,fcntl.F_GETPIPE_SZ)
        need(final_capacity==capacity and fcntl.fcntl(reader,fcntl.F_GETPIPE_SZ)==capacity,"capacity_changed")
        scope["stage"]="writer_retirement"
        unregister(writer);close_owned(writer);writer_live=False
        observe()
        need(os.read(reader,1)==b"","missing_eof")
        eof=1
        data=b"".join(read_images)
        need(matches(n,rows,read_lengths,data,failed,empty,eof) and writes==[PAGE]*(n+1),"reference_trace_mismatch")
        scope.update({"observedRows":rows,"observedReadLengths":read_lengths,"observedWriteLengths":writes,
            "observedBlockedWriteSizes":failed,"emptyReads":empty,"eofReads":eof,
            "observedImageSha256":digest(data),"expectedImageSha256":digest(expected_image(n)),
            "comparedBytes":len(data),"writtenBytes":sum(writes),"finalCapacity":final_capacity,"pipePages":n,
            "fullBackpressureVerified":True,"partialPageStillBlockedVerified":True,"freedSlotWritableVerified":True,
            "refillOrderVerified":True,"noPartialSmallWriteVerified":True,"emptyAndEofDistinguishedVerified":True,
            "capacityPreservedVerified":True})
        scope["stage"]="cleanup"
    except Blocked as ex:
        scope["failureCategory"]=str(ex)
    except OSError as ex:
        scope["failureCategory"]="owned_pipe_backpressure_api_error";scope["errno"]=ex.errno
    finally:
        for fd in reversed(registered[:]):unregister(fd)
        for fd in reversed(owned[:]):close_owned(fd)
        scope["allOwnedObjectsRetired"]=scope["closedDescriptors"]==2 and scope["retiredPollRegistrations"]==2 and not scope["cleanupError"]
    if scope["stage"]=="cleanup" and scope["allOwnedObjectsRetired"] and "failureCategory" not in scope:
        scope.update({"stage":"complete","outcome":"host_pipe_backpressure_oracle_pass","hostPipeBackpressureVerified":True})
    return scope

if __name__=="__main__":
    if sys.argv[1:]==["--self-test"]:
        self_test()
    elif len(sys.argv)==2:
        result=execute();out=Path(sys.argv[1]);out.parent.mkdir(parents=True,exist_ok=True)
        encoded=json.dumps(result,indent=2,sort_keys=True)+"\n";out.write_text(encoded,encoding="utf-8");print(encoded,end="")
        sys.exit(0 if result["hostPipeBackpressureVerified"] else 1)
    else:
        sys.exit(2)
