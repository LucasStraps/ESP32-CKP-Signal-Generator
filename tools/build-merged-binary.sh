#!/usr/bin/env bash
# Builds the firmware for esp32 and merges bootloader, partition table and
# app into one binary that flashes at offset 0x0:
#   esptool.py --chip esp32 write_flash 0x0 <merged.bin>
# Must run inside an ESP-IDF environment (CI uses the pinned espressif/idf
# image). Shared by the CI firmware job and the release workflow so the
# released binary is built exactly as CI builds it.
# Usage: tools/build-merged-binary.sh <output.bin>
set -euo pipefail

out="${1:?usage: $0 <output.bin>}"

. "$IDF_PATH/export.sh"
idf.py set-target esp32
idf.py build

# Create the output directory only now: set-target refuses to clean a
# build/ that exists but is not yet a CMake build directory.
mkdir -p "$(dirname "$out")"
out="$(cd "$(dirname "$out")" && pwd)/$(basename "$out")"

# build/flash_args lists flash mode/freq/size and every image with its offset.
(cd build && python -m esptool --chip esp32 merge_bin -o "$out" @flash_args)
echo "merged binary: $out"
