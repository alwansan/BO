"""Private PulseAudio server for one disposable AVD; no recording or physical sink."""
import contextlib
import json
import os
from pathlib import Path
import re
import secrets
import shutil
import subprocess
import time

def need(ok,reason):
    if not ok:
        raise RuntimeError(reason)

def call(args,env=None,timeout=15):
    return subprocess.run([str(a) for a in args],capture_output=True,text=True,timeout=timeout,env=env)

def ready_tools(r):
    names=("pulseaudio","pactl")
    r["toolsPresentBefore"]=all(shutil.which(x) for x in names)
    r["packageInstallAttempted"]=False
    if not r["toolsPresentBefore"]:
        # Only official runner distro repositories, one attempt; no external mirror.
        r["packageInstallAttempted"]=True
        r["aptUpdateExitCode"]=call(["sudo","apt-get","update"],timeout=120).returncode
        need(r["aptUpdateExitCode"]==0,"pulse_apt_update_failed")
        r["aptInstallExitCode"]=call(["sudo","apt-get","install","-y","--no-install-recommends",
                                    "pulseaudio","pulseaudio-utils"],timeout=180).returncode
        need(r["aptInstallExitCode"]==0,"pulse_apt_install_failed")
    r["toolsPresentAfter"]=all(shutil.which(x) for x in names)
    need(r["toolsPresentAfter"],"pulse_tools_unavailable")

def list_objects(env,kind):
    result=call(["pactl","--format=json","list",kind],env,5)
    need(result.returncode==0,"pulse_inventory_failed")
    value=json.loads(result.stdout)
    need(type(value) is list and len(value)<=64 and all(type(x) is dict for x in value),"pulse_inventory_shape")
    return value

def owned_pid(value,owner):
    # Pulse client process ID is not retained. Require a live process in the
    # launched emulator's own ancestry, not just a program-name string.
    if not isinstance(value,str) or not re.fullmatch(r"[1-9][0-9]{0,9}",value):
        return False
    pid=int(value)
    for _ in range(32):
        if pid==owner:
            return True
        if pid<=1:return False
        try:
            status=(Path("/proc")/str(pid)/"status").read_text()
            m=re.search(r"(?m)^PPid:\s*(\d+)\s*$",status)
            if m is None:return False
            pid=int(m.group(1))
        except OSError:return False
    return False

def inspect(env,sink,owner,r):
    outputs=list_objects(env,"source-outputs")
    if outputs:
        r["sourceOutputsAbsentAtObservations"]=False
        raise RuntimeError("unexpected_recording_stream")
    rows=list_objects(env,"sink-inputs")
    for row in rows:
        props=row.get("properties")
        if row.get("sink")!=sink or type(props) is not dict or not owned_pid(props.get("application.process.id"),owner):
            r["ownedStreamsOnlyAtObservations"]=False
            raise RuntimeError("unverified_pulse_stream_owner")
    r["observations"]+=1
    r["maxOwnedSinkInputs"]=max(r["maxOwnedSinkInputs"],len(rows))
    if any(row.get("corked") is False for row in rows):
        r["uncorkedOwnedSinkInputObserved"]=True

@contextlib.contextmanager
def environment(root,r):
    r.update({"privateServerReady":False,"singleNullSinkVerified":False,
              "emptyPlaybackBeforeBoot":False,"sourceOutputsAbsentAtObservations":True,
              "ownedStreamsOnlyAtObservations":True,"observations":0,"maxOwnedSinkInputs":0,
              "uncorkedOwnedSinkInputObserved":False,"serverStopped":False,
              "backendHelpOutputAdmitted":False,"backendHelpInputDisabledAdmitted":False})
    # Admit the actual emulator's supported backend tokens; never fall back to none.
    out=call(["emulator","-help-audio-out"],timeout=20)
    inp=call(["emulator","-help-audio-in"],timeout=20)
    r["backendHelpOutputAdmitted"]=out.returncode==0 and bool(re.search(r"(?mi)^\s*pa\s+.*pulse",out.stdout+out.stderr))
    r["backendHelpInputDisabledAdmitted"]=inp.returncode==0 and bool(re.search(r"(?m)^\s*none(?:\s|$)",inp.stdout+inp.stderr))
    need(r["backendHelpOutputAdmitted"] and r["backendHelpInputDisabledAdmitted"],"audio_backend_tokens_unverified")
    ready_tools(r)
    private=root/"pulse";private.mkdir(mode=0o700)
    for name in ("runtime","state","config"):(private/name).mkdir(mode=0o700)
    sock=private/"native";cookie=private/"cookie";cookie.write_bytes(secrets.token_bytes(256));cookie.chmod(0o600)
    env=dict(os.environ,PULSE_RUNTIME_PATH=str(private/"runtime"),PULSE_STATE_PATH=str(private/"state"),
             PULSE_CONFIG_PATH=str(private/"config"),PULSE_SERVER="unix:"+str(sock),PULSE_COOKIE=str(cookie),
             PULSE_SINK="black_lab_null",QEMU_AUDIO_DRV="pa")
    # Private Unix socket and cookie authentication; no TCP, microphone,
    # module-udev-detect, default config, volume setting or capture client.
    config=private/"server.pa"
    config.write_text("load-module module-native-protocol-unix socket="+str(sock)+" auth-cookie="+str(cookie)
                      +"\nload-module module-null-sink sink_name=black_lab_null\nset-default-sink black_lab_null\n")
    proc=None
    try:
        with (private/"server.log").open("wb") as log:
            proc=subprocess.Popen(["pulseaudio","-n","--file="+str(config),"--daemonize=no",
                "--use-pid-file=no","--exit-idle-time=-1","--high-priority=no","--realtime=no",
                "--disallow-module-loading=yes","--log-target=stderr"],env=env,stdout=log,stderr=subprocess.STDOUT)
        deadline=time.monotonic()+10
        while time.monotonic()<deadline and proc.poll() is None:
            if sock.is_socket() and call(["pactl","info"],env,5).returncode==0:
                r["privateServerReady"]=True;break
            time.sleep(.2)
        need(r["privateServerReady"],"private_pulse_unavailable")
        sinks=list_objects(env,"sinks")
        r["singleNullSinkVerified"]=(len(sinks)==1 and sinks[0].get("name")=="black_lab_null"
                                    and type(sinks[0].get("index")) is int)
        need(r["singleNullSinkVerified"],"private_null_sink_unverified")
        r["emptyPlaybackBeforeBoot"]=not list_objects(env,"sink-inputs")
        r["sourceOutputsAbsentAtObservations"]=not list_objects(env,"source-outputs")
        need(r["emptyPlaybackBeforeBoot"] and r["sourceOutputsAbsentAtObservations"],"private_server_not_empty")
        yield env,sinks[0]["index"]
    finally:
        if proc is not None:
            if proc.poll() is None:
                proc.terminate()
                try:proc.wait(timeout=10)
                except subprocess.TimeoutExpired:proc.kill();proc.wait(timeout=5)
            r["serverStopped"]=proc.poll() is not None

def connection_pass(r):
    return (all(r.get(k) is True for k in ("backendHelpOutputAdmitted","backendHelpInputDisabledAdmitted",
        "privateServerReady","singleNullSinkVerified","emptyPlaybackBeforeBoot",
        "sourceOutputsAbsentAtObservations","ownedStreamsOnlyAtObservations","uncorkedOwnedSinkInputObserved"))
        and type(r.get("observations")) is int and 1<=r["observations"]<=80
        and type(r.get("maxOwnedSinkInputs")) is int and 1<=r["maxOwnedSinkInputs"]<=64)
