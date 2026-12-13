# Harbour 香港 for Linux x86-64

Extract the whole archive. Open the Harbour folder and start **Play** or run `./Play` from a terminal. No compiler, game installer or network service is required. Keep the executable, launcher, licenses and data folder together in a writable location. Relative files, including F12 screenshots, use this folder.

This build targets glibc 2.34 or newer and an OpenGL 3.3 desktop driver. It needs X11 or Xwayland, plus an audio service compatible with PulseAudio or ALSA. It includes GLFW, GLEW, GLM and the SDL audio backend. GPU drivers and desktop libraries come from the system. For example, on Ubuntu 22.04 and newer install the following runtime packages if missing.

```sh
sudo apt-get install libgl1 libx11-6 libxcursor1 libxi6 libxinerama1 libxrandr2 libpulse0
./Play --place macchina --enter
./Play --place train --quality 0 --size 1280 720
```

Look with the mouse and move with WASD. Use Shift to sprint, Q for extra speed, Space to jump and C to slide. Press P to choose a place, L to find a building or shop and M for the MTR map. E uses a nearby entrance, lift or vehicle. Switch to a drone with F or a camcorder with B. Esc opens settings. F3 displays frame time. Try Fast quality for slower systems.

Check the extracted files with `sha256sum --check SHA256SUMS`. See [source credits](sources.md) for the geography, artwork and audio used in this build. Map data includes © OpenStreetMap contributors.

## Build the portable archive

From a source checkout on Linux x86-64, run `./tools/build-linux.sh` with Docker, Bash, curl, binutils, Python 3 and standard GNU utilities. This builds an Ubuntu 22.04 compiler image and downloads checksum-pinned [dependencies](../tools/native-deps.sh). Only the small compiler configuration enters the build context. The game compiles offline as the current user with read-only mounts for code and dependencies. Native output is in `build-linux`. The archive appears in `dist/Harbour-Linux-x64.tar.gz`. The first run downloads build tools, including the compiler and development headers, and will take longer.

Use `--offline` to reuse the compiler image and the source archives in `raw/linux`. Use `--verify` to compare the archive against the current files. You can set HARBOUR_JOBS to control the build concurrency. For ordinary local development, the `./play` launcher in the checkout uses CMake and installed libraries and needs no container.
