#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
python3 tools/restore-runtime-data.py
: "${ZIG:=zig}"
# Release defaults to refined diagnostics. Explicitly select development capture for private builds.
: "${HFE_DEV_CAPTURE:=0}"
case "$HFE_DEV_CAPTURE" in 0|1) ;; *) echo "HFE_DEV_CAPTURE must be 0 or 1" >&2; exit 1 ;; esac
"$ZIG" c++ -DHFE_RELEASE_UI -DHFE_DEV_CAPTURE="$HFE_DEV_CAPTURE" -std=c++17 -target x86_64-windows-gnu -shared -O2 -s -Wall -Werror -Wno-unused-parameter -Isdk src/*.cpp -o hfe_field_console.dll
