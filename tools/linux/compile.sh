#!/usr/bin/env bash
# Called in the Ubuntu 22.04 build container, without network access.
set -euo pipefail
export LC_ALL=C TZ=UTC SOURCE_DATE_EPOCH=946684800
flags=(-O3 -DNDEBUG -ffunction-sections -fdata-sections -ffile-prefix-map=/work=.)
jobs=${HARBOUR_JOBS:-4}
configure() {
    local src=$1 dest=$2
    shift 2
    cmake -G Ninja -S "/deps/$src" -B "$dest" -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_C_FLAGS=-ffile-prefix-map=/work=. "$@" > "$dest.log" ||
        { tail -50 "$dest.log" >&2; exit 1; }
}
configure SDL2-2.32.10 sdl -DSDL_STATIC=ON -DSDL_SHARED=OFF -DSDL_TEST=OFF \
    -DSDL_TESTS=OFF -DSDL_VIDEO=OFF -DSDL_RENDER=OFF -DSDL_JOYSTICK=OFF \
    -DSDL_SENSOR=OFF -DSDL_HAPTIC=OFF -DSDL_HIDAPI=OFF \
    -DSDL_ALSA=ON -DSDL_ALSA_SHARED=ON -DSDL_PULSEAUDIO=ON -DSDL_PULSEAUDIO_SHARED=ON
configure glfw-3.4 glfw -DGLFW_BUILD_EXAMPLES=OFF -DGLFW_BUILD_DOCS=OFF \
    -DGLFW_BUILD_TESTS=OFF -DGLFW_BUILD_WAYLAND=OFF -DBUILD_SHARED_LIBS=OFF
cmake --build sdl --target SDL2-static --parallel "$jobs"
cmake --build glfw --target glfw --parallel "$jobs"
gcc "${flags[@]}" -DGLEW_STATIC -DGLEW_NO_GLU -I/deps/glew-2.2.0/include \
    -c /deps/glew-2.2.0/src/glew.c -o glew.o
g++ -std=gnu++17 "${flags[@]}" -I/third_party -c /src/images.cpp -o images.o
g++ -std=gnu++17 "${flags[@]}" -DGLEW_STATIC -DGLEW_NO_GLU \
    -I/third_party -I/deps/glfw-3.4/include -I/deps/glm-1.0.1 \
    -I/deps/glew-2.2.0/include -Isdl/include -Isdl/include/SDL2 \
    -Isdl/include-config-release/SDL2 -c /src/main.cpp -o game.o
g++ -s -o harbour game.o images.o glew.o glfw/src/libglfw3.a sdl/libSDL2.a \
    -Wl,--gc-sections -static-libstdc++ -static-libgcc -lGL -ldl -pthread -lrt -lm
objdump -p harbour | grep NEEDED
objdump -T harbour | grep -Eo 'GLIBC_[0-9.]+' | sort -Vu | tail -1
cp /usr/share/doc/gcc-11-base/copyright GCC.txt
cp /usr/share/common-licenses/GPL-3 GPL-3.txt
