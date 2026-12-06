#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/stop_owned_emulator.sh"
tmp="$(mktemp -d)"
pid=
cleanup_test() {
    if [[ -n "$pid" ]]; then stop_owned_emulator "$pid" || true; fi
    rm -rf -- "$tmp"
}
trap cleanup_test EXIT
mkdir "$tmp/avd"
# A child that still writes an AVD file while handling TERM models
# the observed cleanup race, without any emulator or Android SDK.
(
    trap 'sleep 0.5; printf final > "$tmp/avd/late-write"; exit 0' TERM
    printf ready > "$tmp/ready"
    while :; do sleep 0.1; done
) &
pid=$!
for ((i=0;i<40;i++)); do
    [[ -f "$tmp/ready" ]] && break
    sleep 0.05
done
[[ -f "$tmp/ready" ]]
stop_owned_emulator "$pid"
if kill -0 "$pid" 2>/dev/null; then exit 1; fi
[[ "$(cat "$tmp/avd/late-write")" == final ]]
stop_owned_emulator "$pid" # already-exited child is harmless
pid=
if stop_owned_emulator "" || stop_owned_emulator 1; then exit 1; fi
rm -rf -- "$tmp/avd"
[[ ! -e "$tmp/avd" ]]
echo "BO_TLS_OWNED_EMULATOR_SHUTDOWN_PASS: child reaped before AVD removal; synthetic shell fixture"
