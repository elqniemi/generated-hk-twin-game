# Street light, distance and working memory

The same C++ world, local lighting solver and materials run in native OpenGL and browser WebGL 2. Try **High** or **Ultra** with **Auto 30** on a desktop. Start at `--scene departure` for the Star Ferry leaving Central, `--scene nathan --film80` for rain through the upper-deck window and `--scene uphill` for the walk from the cool lamps to Lan Kwai Fong. The browser [scene guide](walks.md) has the same starts. Press **H** for an unobstructed view and **F3** to inspect performance on your machine.

## What changes with quality

The scale numbers below are fractions of the width and height of the canvas. The quality setting controls what the simulation submits to the renderer. Adaptive resolution changes pixel count independently, keeping the display and HUD at their original size.

| Preset | Initial scale | Auto minimum | Indirect light cells | Directions per sweep | Clear skyline limit |
|---|---:|---:|---:|---:|---:|
| Fast | 64% | 40% | 18 × 9 × 18 | 14 | 2.34 km |
| Balanced | 84% | 50% | 28 × 10 × 28 | 14 | 4.72 km |
| High | 100% | 59% | 40 × 14 × 40 | 14 | 8.20 km |
| Ultra | 100% | 64% | 48 × 18 × 48 | 26 | 11.20 km |

Fog limits the skyline to 4.93 km. Blue hour and rainy nights limit it to 8.36 km. The actual reach is the smaller of the weather and preset limits. Terrain, occlusion and haze can hide a building well before that distance. The separate [offline film build](one_frame.md) allows a 16.8 km skyline. It is intentionally excluded from the interactive budgets.

The browser's Auto preset reads the current WebGL device. It favours High or Ultra on capable dedicated hardware and Fast for touch and software graphics. **Auto 30** reduces resolution in small steps near the target and restores detail after sustained headroom. It cannot remove a CPU bottleneck or guarantee 30 frames per second. See [rendering controls](rendering.md) for recovery, camera settings and manual overrides.

## Light that survives a turn

[The diffuse solver](../src/irradiance.hpp) rasterises nearby walls and ground into two-metre cells around the current location. It gathers sky, sun and local light from the scene, including shopfronts and lamps behind the player. A first set of ordered sweeps carries light away from surfaces along discrete directions. The second uses the first result as incident light. A solid cell interrupts the previous ray. An east-facing shop can light the building opposite without shining through an intervening wall.

The solver normally advances four directions per frame. A camera cut or still capture can complete the field immediately. The anchor moves on a four-metre grid on Fast and eight metres otherwise. The previous field remains visible until its replacement is complete. An RGBA8 volume stores square-root encoded colour with a validity weight. One extra layer describes nearby wall bases and the ground for small contact shadows. A complete upload ranges from 12,960 bytes on Fast to 175,104 bytes on Ultra. These are upload sizes, excluding temporary CPU work arrays.

The field captures broad colour and shadow. Two-metre cells can miss narrow openings and moving sources can change faster than the solve. Direct lamps, contact occlusion and the separate interior lighting handle local details. On High and Ultra the nearest shadowed lamps also use cached depth maps. A small exposure meter and a multiscale glow pass keep a shop window luminous without raising every black point in the street. Balanced and above render to RGBA16F where supported. The final image is tone mapped for an ordinary browser canvas or monitor. Fast and devices without a renderable floating-point buffer use RGBA8.

Water combines wave motion, reflected light and the vessel's changing wake. Wet roads use broken reflections and more water near edges. A screen-space reflection loses information at the image boundary or behind an opaque object. The surface and sky model continue there. Passenger-window focus is manual in the game. Camera droplets run down after shelter and stay out of the unaided view.

## Why the far view fits

- Near buildings generate wall bays, window reveals, balconies, light fixtures and entrances. Distant buildings retain the silhouette and larger lighting features. The [skyline](skyline.md) groups 8,504 towers into 813 cells and 211 larger sectors. A measured static buffer fell from 14,579,008 to 8,797,984 bytes.
- The horizon uses concentric rings of decreasing terrain density. On the offline master its largest combined grid stays below the 16-bit restart index. The water mask can reject terrain triangles known to be submerged without cutting through a beach or pier.
- [Light masks](../src/light_masks.hpp) intersect occupancy bits for the three coordinate axes. A set of 48 words describes the candidates for 4,096 spatial cells. A test with 1,572,864 point–light pairs retained all 58,238 effective pairs while evaluating 167,760 candidates. These counts measure work avoided in that test. Actual frame time depends on the driver and the view.
- Nearby parcels must also pass physical checks. See [streets and drainage](streets.md), [trail grading](nature.md), [shops](retail.md), [Ozone](ozone.md) and [ferry geometry](ferry_geography.md). Surveyed positions are retained where possible. Shop layouts, product placement, many finishes and facade fittings are procedural. Some surveyed footprints have no safe entrance or enough depth for a shop. An inaccessible or decorative frontage may remain there.

## Map and memory measurements

The following changes were measured separately. Adding their memory savings together would count some of the same memory twice.

| Test | Before | After | What was held constant |
|---|---:|---:|---|
| Peak resident memory of the isolated native harbour image decoder | 78,120 KiB | 14,352 KiB | All 50,331,648 RGB bytes read in the same order |
| Terrain pack | 36,323,122 B | 25,064,253 B | 49,537,024 height values |
| Streets, paths and blocks | 63,740,439 B | 53,220,632 B | 70,616 tile payloads after reversing the filter |
| Pack reader allocations in WebAssembly | 154,028,040 B | 9,007,480 B | Eleven packs opened with the same geometry |
| WebAssembly heap after a Chromium street start | 368.75 MiB | 192 MiB | High, 1,024 × 660, scale 0.65, rainy Mong Kok |
| Median peak renderer memory while unpacking the single-file edition | 1,575,460 KiB | 1,219,496 KiB | Three Chromium runs per version, same world |

The harbour calculation uses the shader’s two geographic windows, plus a margin for mip filtering. It skips the high-resolution atlas entirely at the default Mong Kok and Nathan Road starts. The GPU still reserves the full texture when a strip is first needed. Splitting the original into eight overlapping JPEGs costs 102,218 additional compressed bytes. The native and WebAssembly tests reconstructed both the full and half-size RGB arrays exactly. The peak numbers come from separate single-process Linux decoder runs using the same library as the game.

The allocation test uses the module allocator. The heap measurement covers WebAssembly linear memory. The last row uses the renderer process high-water mark. Browser UI, GPU memory and the operating-system file cache are separate.

[The vertex filter](../tools/feature_bytes.py) extracts the bit patterns of the three float coordinates, differences them by axis and rearranges their bytes into planes for zlib. Each tile can keep the older representation if smaller. [The runtime reader](../src/feature_points.hpp) reconstructs the exact bits into the destination vertices. The old and new readers agreed on 1,274,838 objects and 6,651,410 vertices in native and WebAssembly sweeps. The pack files and executable in a distribution belong together. Older binaries cannot read the new filtered records.

Linux and Windows use read-only file mappings. The web client reads the active compressed page from the Emscripten filesystem into reusable scratch space. It still downloads the full world. The offline HTML consumes and releases encoded blocks during parsing. The temporary host also compresses individual blocks when useful and verifies their decoded contents in the browser.

The WebGL loader now submits each program with just its shader dependencies. It waits for the link result after other loading work and only reads the individual compiler logs on failure. In the Fast recovery test, Chromium received 146,699 characters of shader source, down from 245,028. The matched native departure frames stayed identical at Fast, High and Ultra. The character count measures how much source the driver receives. Compilation time depends on the device.

## Reproduce the checks

Use a normal release build with tests enabled, then capture the ferry sequence. On headless Linux prefix the capture command with `xvfb-run -a`. The standalone viewer embeds all 18 original 1280 × 720 PNGs and works offline. Put it beside `Harbour.html` to enable the ride links. The photos use the presets' fixed scales, with three still samples where temporal accumulation is available. The **Ride this view** link enables automatic resolution, so a moving browser view can differ.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure -j 4
python3 tools/departure.py --capture build/harbour
python3 tools/walks.py --check-native
```

With Playwright Core on the Node module path and `CHROMIUM` pointing to an installed Chromium binary, run the following from the project root.

```sh
node tests/web-shaders.cjs
node tests/web-first-frame.cjs dist/Harbour.html
node tests/web-departure.cjs dist/Star-Ferry-Comparison.html
node tests/web-ferry-frames.cjs dist/Harbour.html raw/check-ferry
node tests/web-walks.cjs dist/Harbour-Walks.html raw/check-walks
node tests/web-realism.cjs dist/Harbour.html raw/check-glass glass
node tests/web-crossings.cjs dist/Harbour.html raw/check-crossings both
node tests/web-crossings.cjs dist/Harbour.html raw/check-crossings touch
node tests/web-crossings.cjs dist/Harbour.html raw/check-crossings bus
```

The first-frame check boards the number 2 on Nathan Road three times. It samples the camera position and simulation time sent to WebGL with the real clock, a zero-delay launch and a delayed launch. The last case adds 150 ms between launcher frames and a 42 ms pause during the first draw. Both can occur before a passenger sees the street. All three views must start at exactly the same point. Once the first frame is presented, the simulation resumes at 120 physics steps per second of game time.

The development host used Mesa llvmpipe for the native captures and software WebGL in Chromium. They exercise the shader paths, camera, inputs, scene loading and image output. They cannot establish a frame rate on a particular discrete GPU or a phone's thermal limits.
