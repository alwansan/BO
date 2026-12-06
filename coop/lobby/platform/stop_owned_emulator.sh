#!/usr/bin/env bash
# Stop and reap only the asynchronous child started by this shell.
# No host-wide emulator/ADB kill, no cleanup success while its child runs.
stop_owned_emulator() {
    local pid="${1:-}" i
    [[ "$pid" =~ ^[1-9][0-9]*$ && "$pid" != 1 ]] || return 1
    if ! kill -0 "$pid" 2>/dev/null; then
        wait "$pid" 2>/dev/null || true
        return 0
    fi
    kill -TERM "$pid" 2>/dev/null || true
    for ((i=0;i<40;i++)); do
        if ! kill -0 "$pid" 2>/dev/null; then
            wait "$pid" 2>/dev/null || true
            return 0
        fi
        sleep 0.25
    done
    echo "Owned emulator did not exit after TERM; using bounded KILL fallback"
    kill -KILL "$pid" 2>/dev/null || true
    for ((i=0;i<20;i++)); do
        if ! kill -0 "$pid" 2>/dev/null; then
            wait "$pid" 2>/dev/null || true
            return 0
        fi
        sleep 0.25
    done
    echo "Owned emulator still present after bounded shutdown" >&2
    return 1
}
