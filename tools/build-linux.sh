#!/usr/bin/env bash
# Portable binary. For a local development build use ./play instead.
set -euo pipefail
cd "$(dirname "$0")/.."
export LC_ALL=C TZ=UTC SOURCE_DATE_EPOCH=946684800
raw=raw/linux
offline=${1:-}
case "$offline" in
    --verify) exec python3 tools/package-linux.py --verify ;;
    --offline|"") ;;
    *) echo 'Usage: tools/build-linux.sh [--offline|--verify]' >&2; exit 2 ;;
esac
mkdir -p "$raw" build-linux
source tools/native-deps.sh
if [[ -z "$offline" ]]; then docker build -t harbour-hk-linux:jammy tools/linux; fi
mkdir -p build-linux
docker run --rm --network none --user "$(id -u):$(id -g)" -e "HARBOUR_JOBS=${HARBOUR_JOBS:-4}" \
  -v "$PWD/src:/src:ro" -v "$PWD/third_party:/third_party:ro" -v "$PWD/tools/linux:/tools:ro" \
  -v "$PWD/$raw:/deps:ro" -v "$PWD/build-linux:/work" harbour-hk-linux:jammy bash /tools/compile.sh
python3 tools/package-linux.py
