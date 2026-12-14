# Harbour 香港 for Windows x64

Extract the entire ZIP into a writable folder and double-click Harbour.exe.
Keep the data folder beside the executable. The game runs offline on a 64-bit
Windows PC with an OpenGL 3.3 graphics driver. No separate game runtime or
DLL download is needed. This build is unsigned.

Use the mouse and WASD. Press 1 to switch jog and walk. Shift sprints. Press E at
doors, lifts or stopped trains. M opens the city map. K opens the rail map,
I the floor plan and P the location gallery. Z changes minimap range. O
switches its orientation. Search for SYP A2 or Central J3 in the city map,
then choose Directions, Set waypoint or a travel button. J ends guidance.

Press **B** for the tape, body and 35 mm cameras and **H** to hide the HUD.
Use **Y → 5** for the passenger ferries or **L** to find Ozone.
Press **2** on a rainy bus or tram to focus on the glass on High or Ultra.
Press **2** again for the street. See the [walking guide](walks.md) for all 33 starts.
To go directly to a scene, open PowerShell in this folder and try either command.

```powershell
.\Harbour.exe --scene uphill
.\Harbour.exe --scene nathan --film80 --quality 3 --auto-scale
```

Enter Macchina in Wan Chai and approach the McLaren to unlock it. Use E
to drive, U to call or park, C to switch driving views and M then Drives
for the six cross-harbour trips. See [the map guide](atlas.md) and
[driving controls](driving.md).

Esc opens settings, including the world seed and graphics quality. F11 toggles
fullscreen. F12 saves a PNG in the shots folder beside Harbour.exe.

For a 30 FPS target, check F3 while walking. Try **Esc → Auto 30** to adjust
world resolution automatically or **Scale** for a fixed setting. Reduce quality
if frame time stays above 33 ms. Performance depends on your GPU and the scene.
For a lighter startup, open PowerShell in the extracted folder and run

    .\Harbour.exe --seed 852 --place mong-kok --quality 0 --size 1280 720

For a quick test image, run

    .\Harbour.exe --seed 852 --place peak --mute --samples 1 --capture peak.png

The image appears beside Harbour.exe. All relative file arguments use that
folder, even when launching via a shortcut. Keep docs/sources.md and the
included licenses with the game. Map data includes © OpenStreetMap contributors
under ODbL 1.0 and data from the Government of the Hong Kong SAR.

## Build on Linux

From a source checkout on Debian or Ubuntu, install the host tools once.
The builder uses the POSIX-threaded x86_64 MinGW-w64 compiler explicitly.

```sh
sudo apt-get install --no-install-recommends g++-mingw-w64-x86-64-posix \
    cmake ninja-build librsvg2-bin curl ca-certificates python3
./tools/build-windows.sh
```

The output is `dist/Harbour-Windows-x64.zip`. Build products stay in
`build-windows/`. The builder verifies the SHA-256 of every source archive
in `raw/windows/` before unpacking it. Delete the affected archive and run
again if the download is damaged. It compiles from source using at most two
parallel jobs. Set `HARBOUR_JOBS=1` to use one. It leaves the Linux and web
builds alone.

* `./tools/build-windows.sh --offline` rebuilds from the cached archives.
* `./tools/build-windows.sh --verify` checks the ZIP against the current data
  directory, reads every entry, verifies the SHA-256 manifest and checks the
  archived PE with MinGW objdump. It rejects unexpected DLL dependencies.
* Run the normal command again after editing the game, docs or data. The
  builder takes a temporary copy of source and
  data just before compiling. Allow enough space for one extra copy of
  the world. The previous ZIP is replaced only after the new one passes
  verification against that copy. The separate verification command always
  compares against the live checkout.

The ZIP uses sorted entries and fixed timestamps. The PE linker suppresses
timestamps and build paths are remapped. For byte comparisons, keep the same
source, data, docs, system license files and build tools, including binutils,
librsvg, Python and zlib. Compare with `sha256sum dist/Harbour-Windows-x64.zip`.
These checks do not test Windows graphics, sound or frame rate.

The reference Linux host uses Ubuntu 26.04, the POSIX MinGW-w64 GCC 13
package (13.2.0-6ubuntu1+26.1), MinGW-w64 13.0.0, GNU binutils
2.45.90.20260125, CMake 4.2.3, Ninja 1.13.2, librsvg 2.61.3, Python
3.12.3 and zlib 1.3.1. The builder uses the checkout's Python environment
if present and needs only the standard library.

For a native timing check, run this from PowerShell in the extracted folder.
The GUI process writes its benchmark summary to the redirected stream.

```powershell
Start-Process .\Harbour.exe -Wait -RedirectStandardOutput timing.txt -ArgumentList '--seed 852 --size 1280 720 --quality 0 --benchmark-walk 180'
Get-Content timing.txt
```

## Source archives and credits

The fetch commands and pinned hashes are in `tools/native-deps.sh`.
The game uses GLFW for the window and input, GLEW for OpenGL functions,
GLM for mathematics and SDL2 for audio. The build uses static libraries
and GLM headers. [GLFW's hybrid GPU option](https://www.glfw.org/docs/3.4/compile_guide.html#GLFW_USE_HYBRID_HPG)
requests high-performance graphics on supported NVIDIA Optimus and AMD
PowerXpress laptops. The Windows adapter calls
[SDL_SetMainReady](https://wiki.libsdl.org/SDL2/SDL_SetMainReady) before
starting the game. The window and Explorer use the project icon.

* [GLFW 3.4](https://codeload.github.com/glfw/glfw/tar.gz/refs/tags/3.4)
  by Marcus Geelnard, Camilla Löwy and contributors, zlib/libpng license.
* [GLM 1.0.1](https://codeload.github.com/g-truc/glm/tar.gz/refs/tags/1.0.1)
  by G-Truc Creation, MIT option.
* [GLEW 2.2.0](https://github.com/nigels-com/glew/releases/download/glew-2.2.0/glew-2.2.0.tgz)
  by Milan Ikits, Marcelo E. Magallon and Lev Povalahev, modified BSD with
  Mesa and Khronos notices.
* [SDL 2.32.10](https://www.libsdl.org/release/SDL2-2.32.10.tar.gz)
  by Sam Lantinga and contributors, zlib license.
* The [MinGW-w64](https://www.mingw-w64.org/) and [GCC](https://gcc.gnu.org/)
  runtime notices come from the installed distribution packages. The ZIP
  includes the GCC Runtime Library Exception, GPLv3 and MinGW-w64 notices
  alongside the library and font licenses.

See [world data and acknowledgements](sources.md) for the geographic data,
visual assets, earcut and stb credits.
