#!/usr/bin/env bash
# Checks that a merged firmware binary is flashable at offset 0x0 on an
# ESP32: bootloader image at 0x1000, partition table at 0x8000, app image
# at 0x10000 (the default single-app partition layout).
# Usage: tools/check-merged-binary.sh <merged.bin>
set -euo pipefail

bin="${1:?usage: $0 <merged.bin>}"
[ -f "$bin" ] || { echo "FAIL: $bin does not exist" >&2; exit 1; }

hex_at() { od -An -tx1 -j "$1" -N "$2" "$bin" | tr -d ' \n'; }

fail=0
expect() { # offset length expected-hex what
  local got
  got="$(hex_at "$1" "$2")"
  if [ "$got" = "$3" ]; then
    echo "ok:   $4 at $(printf '0x%x' "$1")"
  else
    echo "FAIL: $4 at $(printf '0x%x' "$1"): expected $3, got '${got}'" >&2
    fail=1
  fi
}

expect $((0x1000))  1 e9   "bootloader image magic"
expect $((0x8000))  2 aa50 "partition table magic"
expect $((0x10000)) 1 e9   "app image magic"

if [ "$fail" -eq 0 ]; then
  echo "merged binary OK: $bin ($(stat -c %s "$bin") bytes)"
fi
exit "$fail"
