#!/usr/bin/env bash
# Produce a self-contained offline WebGL 2 build and a conventional multi-file build.
set -euo pipefail
cd "$(dirname "$0")/.."
build="${1:-build-web}"
destination="${2:-dist/Harbour.html}"
emcmake cmake -S . -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build "$build" --target harbour --parallel 3
python3 tools/pack_web.py "$build" "$destination"
