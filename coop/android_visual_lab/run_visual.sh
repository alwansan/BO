#!/usr/bin/env bash
# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
set -euo pipefail
: "${RUNNER_TEMP:?}"
work="$RUNNER_TEMP/black-visual"
if [[ "${LAB_MODE:-baseline}" == dual ]]; then
  trap 'adb -s emulator-5556 emu kill >/dev/null 2>&1 || true' EXIT
  bash coop/android_visual_lab/boot_guest.sh
  status=0
  python3 coop/android_visual_lab/dual_runner.py \
    --apk "$work/test.apk" --iso "$work/game.iso" --fixture-apk "$work/fixture.apk" \
    --private "$work/raw" --summary "$work/summary.json" || status=$?
  mkdir -p "$work/raw"
  cp "$work/guest-emulator.log" "$work/raw/guest-emulator.log"
  exit "$status"
fi
# Only the explicitly dispatched single-emulator offline fixtures.
if [[ "${LAB_MODE:-}" == baseline && "${ISO_MODE:-}" == fixture-provider && -f "${GITHUB_EVENT_PATH:-}" ]] &&
   [[ "$(jq -r '.inputs.apk_run' "$GITHUB_EVENT_PATH")" =~ ^(50595009231|50597374596|50599590686|50602792837|50605219556|50613126808)$ ]]; then
  python3 coop/android_visual_lab/runner.py \
    --apk "$work/test.apk" --iso "$work/game.iso" --iso-mode "${ISO_MODE:-fixture-provider}" \
    --fixture-apk "$work/fixture.apk" --smart-startup --stop-at-menu \
    --reduced-emulator-display --emulator-density 120 \
    --private "$work/raw" --summary "$work/summary.json"
  exec python3 coop/android_visual_lab/local_preview.py "$work"
fi
python3 coop/android_visual_lab/runner.py \
  --apk "$work/test.apk" --iso "$work/game.iso" --iso-mode "${ISO_MODE:-fixture-provider}" \
  --fixture-apk "$work/fixture.apk" --smart-startup --open-first-mission \
  --reduced-emulator-display --private "$work/raw" --summary "$work/summary.json"
