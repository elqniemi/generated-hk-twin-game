#!/usr/bin/env bash
# Cross-build from pinned sources. Keep the native and WebAssembly trees intact.
set -euo pipefail
cd "$(dirname "$0")/.."
export LC_ALL=C TZ=UTC SOURCE_DATE_EPOCH=946684800
raw=raw/windows
out=build-windows
target=x86_64-w64-mingw32
cc=$target-gcc-posix
cxx=$target-g++-posix
python=python3
if [[ -x .venv/bin/python ]]; then python=.venv/bin/python; fi
case "${1:-}" in
    --verify) exec "$python" tools/package-windows.py verify ;;
    --offline|"") ;;
    *) echo 'Usage: tools/build-windows.sh [--offline|--verify]' >&2; exit 2 ;;
esac
offline=${1:-}
jobs=${HARBOUR_JOBS:-2}
[[ $jobs == 1 || $jobs == 2 ]] || { echo 'Set HARBOUR_JOBS to 1 or 2' >&2; exit 2; }
for cmd in "$cc" "$cxx" "$target-windres" "$target-objdump" cmake ninja rsvg-convert "$python"; do
    command -v "$cmd" >/dev/null || { echo "Missing $cmd. See docs/windows.md" >&2; exit 1; }
done
mkdir -p "$raw" "$out"
source tools/native-deps.sh

configure() {
    local src=$1 dest=$2
    shift 2
    cmake -G Ninja -S "$raw/$src" -B "$out/$dest" \
        -DCMAKE_POLICY_VERSION_MINIMUM=3.5 -DCMAKE_SYSTEM_NAME=Windows \
        -DCMAKE_SYSTEM_PROCESSOR=x86_64 -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_C_COMPILER="$cc" -DCMAKE_RC_COMPILER="$target-windres" \
        "-DCMAKE_C_FLAGS=-ffile-prefix-map=\"$PWD\"=." "$@" > "$out/$dest.log" ||
        { tail -50 "$out/$dest.log" >&2; exit 1; }
}
configure SDL2-2.32.10 sdl -DSDL_STATIC=ON -DSDL_SHARED=OFF -DSDL_TEST=OFF \
    -DSDL_TESTS=OFF -DSDL_VIDEO=OFF -DSDL_RENDER=OFF -DSDL_JOYSTICK=OFF \
    -DSDL_SENSOR=OFF -DSDL_HAPTIC=OFF -DSDL_HIDAPI=OFF
configure glfw-3.4 glfw -DGLFW_BUILD_EXAMPLES=OFF -DGLFW_BUILD_DOCS=OFF \
    -DGLFW_BUILD_TESTS=OFF -DGLFW_USE_HYBRID_HPG=ON -DBUILD_SHARED_LIBS=OFF
cmake --build "$out/sdl" --target SDL2-static --parallel "$jobs"
cmake --build "$out/glfw" --target glfw --parallel "$jobs"

"$python" tools/package-windows.py icon
"$target-windres" -I "$out" tools/windows/harbour.rc -O coff -o "$out/resources.o"
flags=(-O3 -DNDEBUG "-ffile-prefix-map=$PWD=." -ffunction-sections -fdata-sections)
"$cc" "${flags[@]}" -DGLEW_STATIC -I"$raw/glew-2.2.0/include" \
    -c "$raw/glew-2.2.0/src/glew.c" -o "$out/glew.o"
# Other builds may regenerate shaders or packs while game.o is compiling.
# Freeze them with the C++ inputs for this build, then discard the copy.
snapshot=$(mktemp -d "$out/inputs.XXXXXXXX")
trap 'rm -rf -- "$snapshot"' EXIT
mkdir "$snapshot/tools"
cp -a --reflink=auto src third_party data docs licenses "$snapshot/"
cp -a tools/windows "$snapshot/tools/"
for file in LICENSE*; do
    if [[ -f $file ]]; then cp "$file" "$snapshot/"; fi
done
echo "Compiling Harbour with $("$cxx" -dumpfullversion)"
(
    root=$PWD
    cd "$snapshot"
    "$cxx" -std=gnu++17 "${flags[@]}" -Wa,-mbig-obj -DGLEW_STATIC \
        -Ithird_party -I"$root/$raw/glfw-3.4/include" -I"$root/$raw/glm-1.0.1" \
        -I"$root/$raw/glew-2.2.0/include" -I"$root/$out/sdl/include" \
        -I"$root/$out/sdl/include/SDL2" -I"$root/$out/sdl/include-config-release/SDL2" \
        -c tools/windows/entry.cpp -o "$root/$out/game.o"
    "$cxx" -std=gnu++17 "${flags[@]}" -Ithird_party -c src/images.cpp -o "$root/$out/images.o"
    "$cxx" -std=gnu++17 "${flags[@]}" -c src/pack_windows.cpp -o "$root/$out/pack_windows.o"
)
"$cxx" "$out/game.o" "$out/images.o" "$out/pack_windows.o" "$out/resources.o" "$out/glew.o" \
    "$out/glfw/src/libglfw3.a" "$out/sdl/libSDL2.a" \
    -static -mwindows -s -Wl,--no-insert-timestamp,--gc-sections,--stack,16777216 \
    -lopengl32 -lgdi32 -lwinmm -limm32 -lole32 -loleaut32 -lversion -luuid \
    -ladvapi32 -lsetupapi -lshell32 -o "$out/Harbour.exe"
"$python" tools/package-windows.py package "$snapshot"
