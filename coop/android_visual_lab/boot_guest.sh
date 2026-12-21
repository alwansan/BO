#!/usr/bin/env bash
# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
set -euo pipefail
: "${ANDROID_HOME:?}" "${RUNNER_TEMP:?}"
name="black-coop-guest"
echo no | "$ANDROID_HOME/cmdline-tools/latest/bin/avdmanager" create avd \
  --name "$name" --package 'system-images;android-35;google_apis;x86_64' --device pixel_2
# Give the host world producer more CPU headroom under runner contention.
# Change only the guest child, before it creates vCPU and SwiftShader threads.
python3 "$(dirname "$0")/guest_priority.py" "$ANDROID_HOME/emulator/emulator" -avd "$name" -port 5556 -no-window -no-audio \
  -no-boot-anim -no-snapshot -gpu swiftshader_indirect -memory 2048 -cores 2 -partition-size 8192 \
  >"$RUNNER_TEMP/black-visual/guest-emulator.log" 2>&1 &
echo "$!" >"$RUNNER_TEMP/black-visual/guest-emulator.pid"
timeout 240 adb -s emulator-5556 wait-for-device
# Bounded device-boot readiness, not completion polling of an asynchronous job.
for attempt in $(seq 1 90); do
  if [[ "$(adb -s emulator-5556 shell getprop sys.boot_completed | tr -d '\r')" == 1 ]]; then
    adb -s emulator-5556 shell input keyevent KEYCODE_WAKEUP
    adb -s emulator-5556 shell wm dismiss-keyguard
    grep -Fxq 'BO_GUEST_LAUNCH_NICE_DELTA=3' "$RUNNER_TEMP/black-visual/guest-emulator.log"
    echo 'BO_GUEST_LAUNCH_NICE_DELTA=3'
    exit 0
  fi
  sleep 2
done
exit 1
