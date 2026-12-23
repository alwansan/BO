#!/usr/bin/env bash
# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
mkdir "$tmp/cpu" "$tmp/kernel"
touch "$tmp/cpu/x86_context.h" "$tmp/kernel/kernel.h" "$tmp/kernel/memory.h"
"${CXX:-g++}" -std=c++20 -Wall -Wextra -Werror -pedantic -pthread -O1 -g \
  -fsanitize=address,undefined -I "$tmp" "$@" \
  "$(dirname "$0")/test_room_original_setup_camera.cpp" -o "$tmp/test"
UBSAN_OPTIONS=halt_on_error=1 "$tmp/test"
