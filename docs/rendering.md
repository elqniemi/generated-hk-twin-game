# Camera, image quality and capture

**Eyes** is the normal first-person camera. Use the wheel or square brackets to adjust its vertical field of view from 35° to 108°. The settings menu includes walking sway. The gait combines foot phase, lateral sway, a repeatable step variation and a brief landing response. **B** switches to the camcorder, including scan lines, tracking error, lens distortion, chromatic bleed and scratches. **F** starts a free-flight drone and remembers the walking position. Use Space to climb, Ctrl to descend and F again to return.

## Rendering modes

* **Fast** renders the world at 58% of the window dimensions. It keeps the geometry, shop photography and text. Native Fast also tests groups of triangles and individual instances against the camera and a conservative building visibility buffer. It drops some fine trim, very thin objects and distant details. It uses a simpler lighting pass. On a level or moderately tilted lens, native Fast reprojects a depth image for the distant skyline. The source position and angle snap to a fixed world grid, independently of the direction of approach. Steep views, extreme lenses and nearby landmarks use direct drawing. Set `HARBOUR_NO_DISTANT=1` to compare.
* **Balanced** starts at 84%. It uses material normal and roughness maps, sky and sun visibility maps, contact occlusion and screen-space reflection. It integrates subpixel samples from earlier frames at the full display resolution.
* **High** starts at the display resolution. It increases geometry range, near detail, lighting resolution, crowd budget and occlusion sampling. Native Balanced, High and Ultra preserve bright highlights in a floating-point intermediate buffer. The WebGL build uses RGBA8.
* **Ultra** uses the full display resolution. It extends building, street, lighting and prop distances. It uses a 4096-pixel shadow map compared with 3072 on High, a 26-step reflection trace and 23 occlusion rays. Nearby [shopfronts and market stands](ultra_street.md) gain extra 3D fittings. Start with `--quality 3` or select Ultra in the browser or settings.

On Balanced, High and Ultra, rain falls in the scene. The sky depth map shelters drops under roofs and the ground shader scatters expanding ripples through puddles. Screen-space reflections use the current frame and fade as the reflected surface leaves the view. Rain and ripples are driven by world coordinates, seed and simulation time.

### Browser startup and recovery

The Windows browser default is Fast. Other desktops default to Balanced. An explicit `?quality=0`, `1`, `2` or `3` selects Fast through Ultra. For the lowest startup load, open `?station=CEN&safe=1`. Compatibility mode overrides the URL quality and scale. On Fast it limits the canvas width to 1024 pixels and starts the world at 50% with Auto 30 enabled.

The browser uses one WebGL 2 context. The game allocates depth for its offscreen scene and only colour for presentation. Startup spreads uploads over animation frames and checks for completion of asynchronous shader linking when supported. Fast loads only the lightweight material program, omits the normal array and uploads smaller colour textures. Fast and Balanced use lower-resolution aerial imagery. An underground start defers aerial pages until the surface becomes visible. The same city data and procedural seed drive all settings.

After a graphics reset, Harbour releases the pointer, stops audio and restarts once in compatibility mode. This starts a new session at your chosen departure, so a walk or drive in progress will restart. The browser profile still holds saved places and vehicle discovery when local storage is available. If the retry also fails, use **Graphics details** to inspect the failed stage and renderer. The game sends no diagnostic data to a server.

To exercise recovery against the packaged game with Playwright Core installed, run `node tests/web-graphics.cjs dist/Harbour.html`. Set `CHROMIUM` to a custom browser executable if needed. For Firefox on a Linux test host, run `BROWSER=firefox xvfb-run -a node tests/web-graphics.cjs dist/Harbour.html`. The test uses the browser's context-loss extension and simulates a memory warning and an unavailable WebGL API.

### Keeping controls responsive

The pause menu reuses the most recent world image. Quality and resolution changes take effect on resuming play. The controls, minimap and map stay at display resolution.

* **Esc → Auto 30** targets 30 frames per second by varying the resolution of the world between 40% and the selected preset's starting scale. It samples active gameplay, ignores isolated stalls and requires sustained spare time before increasing resolution. It cannot remove a CPU bottleneck or guarantee a particular frame rate. The native switch is `--auto-scale`. The browser accepts `?scale=auto`.
* **Scale** switches to a fixed resolution and cycles through 84%, 67%, 50% and 100%. This keeps the same buildings, pedestrians, props, physics, shadows and rail service. Choosing a quality preset resets the fixed scale. For a specific size use `--scale 0.67` or `?quality=3&scale=0.67`.
* The default stays fixed outside browser compatibility mode. Automatic resolution is disabled for still captures, frame sequences and benchmark runs, where repeatability matters.

All settings keep the interface at window resolution. Override the internal size with `--scale`. The cost of the scene also depends on the number of building edges, surfaces, fittings, moving vehicles and characters in view. F3 displays the internal resolution and the number of triangles submitted for the last frame.

## Temporal sampling

Balanced, High and Ultra jitter the projection inside a pixel. A second shader compares the new image to the previous view, correcting for camera motion and rejecting mismatched depth. It clips historical brightness and chroma to a small neighbourhood of the current image before a mild sharpening pass. The interface and raw player position remain outside the sample sequence. Teleports, seed and weather changes, large camera cuts and resizing invalidate history. Independently moving objects have no per-object motion vectors. Moving glass, train doors, foliage and reflections can still ghost or shimmer. The camcorder uses its own intentionally unstable image.

Use `--no-taa` to disable temporal integration. For a single native still, Balanced evaluates two samples, High four and Ultra eight, with the simulation held at exactly the requested time. Choose `--samples 1` for one ordinary spatial sample or increase to 16. The same renderer, build, world pack, seed, time, viewpoint, controls and settings should reproduce the same picture. A live temporal sequence depends on the previous frames. Different drivers may round differently.

## Shutter and GPU features

Use `--shutter 100` for camera motion blur on a fast walk or a tracking shot. The value is an angle in degrees per frame. For example, 180° at 24 fps exposes for 1/48 second. The default is zero. In the native Balanced, High and Ultra temporal pass, camera reprojection determines the direction of travel at each pixel. Up to eleven samples approximate the exposure, rejecting depth changes and limiting the footprint to 16 pixels. The effect skips the HUD, static captures, the camcorder, train rides and the Observation Wheel. It models camera motion only. A passing vehicle does not have its own velocity buffer.

Harbour runs on OpenGL 3.3 and WebGL 2. The game and the showcase use the engine's own temporal reconstruction. They require no NVIDIA libraries and use no generated intermediate frames.

I checked [NVIDIA's DLSS 5 developer notes](https://developer.nvidia.com/blog/whats-new-for-game-developers-dlss-5-with-3d-guided-neural-rendering-nvidia-ace-updates-and-new-rtx-kit-capabilities) and the [Streamline integration guide](https://github.com/NVIDIA-RTX/Streamline/blob/main/docs/ProgrammingGuide.md). DLSS 5 enhances one rendered frame at a time using colour and engine motion vectors on supported RTX hardware. [Multi Frame Generation](https://developer.nvidia.com/rtx/dlss) is a separate feature. The documented native integration paths use Windows graphics APIs or Vulkan. There is no documented drop-in path for the game's GL contexts. A future implementation needs a compatible native rendering backend, motion vectors for moving geometry, an isolated pre-HUD colour buffer and testing on supported hardware.

## Make a still

Press H to hide the interface and **F12** to write a PNG under `shots/` in the native game. To reproduce a precise image from the repository root, try the following commands.

```sh
mkdir -p shots
build/harbour --seed 852 --time 2 --place mong-kok --weather 0 --quality 2 \
  --fov 56 --size 1920 1080 --samples 8 --no-hud --capture shots/rain.png
build/harbour --station MOK --line TWL --platform 2 --dwell 5 --no-hud \
  --size 1920 1080 --capture shots/platform.png
```

## Record a local replay with stereo sound

The native capture utility needs FFmpeg with H.264 and AAC support or Python's optional `imageio-ffmpeg` package. A graphical session is required for OpenGL. Headless Linux users can prefix each command with `xvfb-run -a`.

```sh
python3 tools/film.py --seconds 6.4 --move walk --pan -14 --tilt -3 \
  shots/mong-kok.mp4 -- --place mong-kok --weather 0 --quality 2 --fov 58
python3 tools/film.py --seconds 13.5 --pan 51 --tilt 1 shots/ride.mp4 -- \
  --station MOK --line TWL --platform 2 --ride 14.5 --yaw -.19 --quality 2
```

Options before the output path configure the replay. Arguments after the separator configure the game. Use `--hud` to include overlays. The tool streams the native frame buffer to the encoder, mixing 48 kHz stereo samples directly from the game. Use `--fps 24`, `--fps 30` (default) or `--fps 60`. These settings produce 2,000, 1,600 or 800 stereo sample pairs per frame. The simulation runs at a fixed 120 Hz during recording, which can take longer than real time. See the [five-minute film](film.md) for a complete edit and mix. For a performance measurement use `--benchmark 180` or `--benchmark-walk 180` in the game and check the reported average and 95th percentile frame times.

Supply `--track path.txt` for per-frame controls. Each nonempty line specifies forward, strafe and vertical input in the range from −1 to 1, yaw and pitch deltas in radians, and a string of keys. Use a dash for no keys. S means sprint, Q super sprint, J jump and C crouch. E, X, G, F, T, B, N, V, H and M trigger the corresponding game action on that frame. Lines starting with a hash are comments. Optional fields after the keys specify the field of view, then a world position for controlled drone flights. A position requires drone mode. Track length determines movie length.
