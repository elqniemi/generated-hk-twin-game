# Harbour 香港 for Linux x86-64

Extract the whole archive. Open the Harbour folder and start **Play** or run `./Play` from a terminal. No compiler, game installer or network service is required. Keep the executable, launcher, licenses and data folder together in a writable location. Relative files, including F12 screenshots, use this folder.

This build targets glibc 2.34 or newer and an OpenGL 3.3 desktop driver. It needs X11 or Xwayland, plus an audio service compatible with PulseAudio or ALSA. It includes GLFW, GLEW, GLM and the SDL audio backend. GPU drivers and desktop libraries come from the system. For example, on Ubuntu 22.04 and newer install the following runtime packages if missing.

```sh
sudo apt-get install libgl1 libx11-6 libxcursor1 libxi6 libxinerama1 libxrandr2 libpulse0
./Play --place macchina --enter
./Play --place train --quality 0 --size 1280 720
./Play --scenes
./Play --scene nathan --film80 --quality 3 --auto-scale
```

Look with the mouse and move with WASD. Press 1 to switch between jogging and walking. Use Shift to sprint, Q for extra speed, Space to jump and C to slide. Press P to choose a place, L to find a building or shop, M for the [city map](atlas.md), K for rail and I for floor plans. Z changes minimap range, O changes orientation and J ends guidance. E uses a nearby entrance, lift or vehicle. Switch to a drone with F. B cycles the four lenses and H hides the HUD. As a passenger on a rainy bus or tram, press 2 to focus on the glass on High or Ultra. Press 2 again for the street. Use Y then 5 to choose a ferry and L to find Ozone or Mid-Levels. See the [33 scene starts](walks.md). Esc opens settings. F3 displays frame time. Try **Auto 30** to adapt the scene resolution or **Fast** for slower systems.

Enter Macchina in Wan Chai and approach the McLaren. Use E to drive, U to call or park, C to change driving cameras and M then Drives for the six harbour trips. See [driving controls](driving.md).

Check the extracted files with `sha256sum --check SHA256SUMS`. See [source credits](sources.md) for the geography, artwork and audio used in this build. Map data includes © OpenStreetMap contributors.

## Build the portable archive

From a source checkout on Linux x86-64, run `./tools/build-linux.sh` with Docker, Bash, curl, binutils, Python 3 and standard GNU utilities. This builds an Ubuntu 22.04 compiler image and downloads checksum-pinned [dependencies](../tools/native-deps.sh). Only the small compiler configuration enters the build context. The game compiles offline as the current user with read-only mounts for code and dependencies. Native output is in `build-linux`. The archive appears in `dist/Harbour-Linux-x64.tar.gz`. The first run downloads build tools, including the compiler and development headers, and will take longer.

Use `--offline` to reuse the compiler image and the source archives in `raw/linux`. Use `--verify` to compare the archive against the current files. You can set HARBOUR_JOBS to control the build concurrency. For ordinary local development, the `./play` launcher in the checkout uses CMake and installed libraries and needs no container.
