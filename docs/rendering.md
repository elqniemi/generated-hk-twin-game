# Camera, image quality and capture

**Eyes** is the normal first-person camera. Use the wheel or square brackets to adjust its vertical field of view from 35° to 108°. The settings menu includes walking sway. The gait combines foot phase, lateral sway, a repeatable step variation and a brief landing response. **1** toggles the original 3.85 m/s jog and a 1.6 m/s walk. The 120 Hz movement simulation keeps yaw attached to the mouse. Small head movements follow the acceleration of the body and individual stair rises. Adjust sway from zero to 150% in settings.

**B** cycles Eyes → Camcorder → Body cam → 35 mm. The camcorder has a gently curved wide lens, drifting analogue colour, moving grain and a soft edge falloff. It has no recording overlay. Body cam sits lower, sees a wider angle, and responds to footfalls and turns with a slight rolling readout. The warm 35 mm print has fine grain, gate weave and red halation around bright edges. Rain beads only appear on camera lenses. They drain over the next few seconds under cover. Use `--camcorder`, `--bodycam` or `--film80`, or add `?lens=camcorder`, `?lens=bodycam` or `?lens=film80` in the browser.

**2** changes focus on High and Ultra when you are a passenger looking through a rainy bus, minibus, tram or Light Rail window. On a touchscreen use **More → Focus rain**. Press again to look through the drops at the street. The focus change takes 1.31 seconds and can reverse partway. It stays where you leave it for that interior view. Exterior views, dry weather and the driving controls restore distance focus. Windscreen wipers sweep the driver’s view. Drops on the vehicle glass are separate from water on a camera lens, so you can also see them through Eyes.

To try the same stretch as the film, use `--scene nathan --film80 --quality 3 --auto-scale`. The game starts focused on the street. The timed seven-second shot belongs to [One Frame Ahead](one_frame.md). For a still focused on water, add `--window-focus glass` or `&focus=glass` to a browser passenger link.

**F** starts a free-flight drone and remembers the walking position. Use Space to climb, Ctrl to descend and F again to return.

## Rendering modes

* **Fast** renders the world at 64% of the window dimensions. It keeps the geometry, shop photography and text. Native Fast also tests groups of triangles and individual instances against the camera and a conservative building visibility buffer. It drops some fine trim, very thin objects and distant details. It uses a simpler lighting pass. On a level or moderately tilted lens, native Fast reprojects a depth image for the distant skyline. The source position and angle snap to a fixed world grid, independently of the direction of approach. Steep views, extreme lenses and nearby landmarks use direct drawing. Set `HARBOUR_NO_DISTANT=1` to compare.
* **Balanced** starts at 84%. It uses material normal and roughness maps, sky and sun visibility maps, contact occlusion and screen-space reflection. It integrates subpixel samples from earlier frames at the full display resolution.
* **High** starts at the display resolution. It increases geometry range, near detail, lighting resolution, crowd budget and occlusion sampling. Balanced, High and Ultra use a floating-point RGBA16F scene buffer on native GL and on WebGL 2 with floating-point colour attachment support. Unsupported or incomplete attachments fall back to RGBA8. The HDR scene is tone mapped for a standard display.
* **Ultra** uses the full display resolution. It extends building, street, lighting and prop distances. It uses a 4096-pixel shadow map compared with 3072 on High, a 26-step reflection trace and 23 occlusion rays. Nearby [shopfronts and market stands](ultra_street.md) gain extra 3D fittings. Start with `--quality 3` or select Ultra in the browser or settings.

On Balanced, High and Ultra, rain falls in the scene. The sky depth map shelters drops under roofs and the ground shader scatters expanding ripples through puddles. Screen-space reflections use the current frame and fade as the reflected surface leaves the view. Rain and ripples are driven by world coordinates, seed and simulation time.

### Browser startup and recovery

Browser **Auto** selects a graphics preset on the actual WebGL context before texture allocation. It uses Fast for touch and software graphics, Balanced for lower limits, integrated profiles or missing float support, High for most other adapters, and Ultra for recognised higher-end desktop GPUs with sufficient limits. The GPU name remains local. Browsers that mask it can select High. Auto keeps adaptive resolution enabled. An explicit `?quality=0`, `1`, `2` or `3` selects Fast through Ultra. For the lowest startup load, open `?station=CEN&safe=1`. Compatibility mode overrides the URL quality and scale. On Fast it limits the canvas width to 1024 pixels and starts the world at 50% with Auto 30 enabled.

The browser uses one WebGL 2 context. The game allocates depth for its offscreen scene and only colour for presentation. Startup spreads uploads over animation frames. Fast omits the normal array, uses smaller colour textures and never requests the full street material. Fast and Balanced use lower-resolution aerial imagery. An underground start defers aerial pages until the surface becomes visible. The same city data and procedural seed drive all settings.

### Browser shader startup

On Windows and Direct3D, Harbour presents the street with a compact material program first. This keeps the selected view distance, transport, collision, lighting probes, shop signs and camera effects. Windows, reflections, water and some surfaces have simpler shading. After two frames, browsers with `KHR_parallel_shader_compile` start linking the selected detail program. The game checks completion at most five times per second while you play. It checks link status only after completion, even if the driver takes minutes. The switch keeps the same game and context, resets temporal history and redraws the distant backdrop. Each program is linked at most once per session.

If linking fails or Windows lacks the extension, the compact materials stay active. On Windows, reloading the same tab within ten minutes of an unfinished link also skips the detailed program for one launch when session storage is available. The marker contains only a timestamp. It clears after the first detailed frames. Other platforms can start the requested link during texture uploads.

Use [quick materials](https://hongkongtwinthegame.elmeriniemi.com/?shaders=quick) or append `?shaders=quick` to an offline game URL to skip both larger material programs. Use `&shaders=quick` if the URL already has options. The graphics preset still controls the rest of the renderer. To explicitly request the selected material program even on Windows without asynchronous linking, use `?shaders=full`. This can block startup on those drivers. The Fast preset still selects its smaller program.

After a graphics reset, Harbour releases the pointer, stops audio and restarts once in compatibility mode. This starts a new session at your chosen departure, so a walk or drive in progress will restart. The browser profile still holds saved places and vehicle discovery when local storage is available. If the retry also fails, use **Graphics details** to inspect the failed stage and renderer. The game sends no diagnostic data to a server.

To exercise recovery against the packaged game with Playwright Core installed, run `node tests/web-graphics.cjs dist/Harbour.html`. Set `CHROMIUM` to a custom browser executable if needed. For Firefox on a Linux test host, run `BROWSER=firefox xvfb-run -a node tests/web-graphics.cjs dist/Harbour.html`. The test uses the browser's context-loss extension and simulates a memory warning and an unavailable WebGL API.

Run `node tests/web-material-start.cjs dist/Harbour.html` to exercise a delayed link, a rejected link, a missing extension, quick mode and a same-tab reload. The test uses a real WebGL context with simulated Windows GPU identification and controlled completion signals. It checks movement before promotion, the active material, context count and WebGL errors. The test also accepts a hosted URL in place of the file.

### Keeping controls responsive

The pause menu reuses the most recent world image. Quality and resolution changes take effect on resuming play. The controls, minimap and map stay at display resolution.

* **Esc → Auto 30** targets 30 frames per second by varying the resolution of the world between a preset-specific minimum and its starting scale. Fast runs from 40–64%, Balanced from 50–84%, High from 59–100% and Ultra from 64–100%. It samples active gameplay, ignores isolated stalls and requires sustained spare time before increasing resolution. It cannot remove a CPU bottleneck or guarantee a particular frame rate. The native switch is `--auto-scale`. The browser accepts `?scale=auto`.
* **Scale** switches to a fixed resolution and cycles through 84%, 67%, 50% and 100%. This keeps the same buildings, pedestrians, props, physics, shadows and rail service. Choosing a quality preset resets the fixed scale. For a specific size use `--scale 0.67` or `?quality=3&scale=0.67`.
* A manual desktop preset starts at its fixed resolution unless Auto 30 is requested. Browser Auto, touch Fast and compatibility mode enable it by default. Automatic resolution is disabled for still captures, frame sequences and benchmark runs, where repeatability matters.

All settings keep the interface at window resolution. Override the internal size with `--scale`. The cost of the scene also depends on the number of building edges, surfaces, fittings, moving vehicles and characters in view. F3 displays the internal resolution and the number of triangles submitted for the last frame.

## Temporal sampling

Balanced, High and Ultra jitter the projection inside a pixel. A second shader compares the new image to the previous view, correcting for camera motion and rejecting mismatched depth. It clips historical brightness and chroma to a small neighbourhood of the current image before a mild sharpening pass. The interface and raw player position remain outside the sample sequence. Teleports, seed and weather changes, large camera cuts and resizing invalidate history. Independently moving objects have no per-object motion vectors. Moving glass, train doors, foliage and reflections can still ghost or shimmer. All three camera treatments run after this reconstruction, so the grain, rolling readout and droplets never enter the city history.

Use `--no-taa` to disable temporal integration. For a single native still, Balanced evaluates two samples, High four and Ultra eight, with the simulation held at exactly the requested time. Choose `--samples 1` for one ordinary spatial sample or increase to 16. The same renderer, build, world pack, seed, time, viewpoint, controls and settings should reproduce the same picture. A live temporal sequence depends on the previous frames. Different drivers may round differently.

## Lens softness and camera motion

Open **Esc** and choose a viewpoint. The **Softness** and **Motion blur** buttons cycle independently, including Off, for that lens. Switching with **B** remembers each setting for the current session. **H** hides the ordinary HUD.

| View | Softness | Shutter |
|---|---:|---:|
| Eyes | Off | Off |
| Tape | 70% | 135° |
| Body cam | 30% | 90° |
| 35 mm | 20% | 150° |

Softness is visible even in a still frame. Four off-axis samples diffuse light around a sharp core. The radius follows the display resolution so Auto 30 can adjust the internal resolution independently. The motion control sets the shutter angle. A 180° shutter at 30 fps integrates half a frame of camera movement, roughly 1/60 s. Long frames have a capped exposure to prevent streaks when a tile finishes loading.

For a soft bodycam with motion disabled use `?lens=bodycam&softness=40&shutter=0` or `--bodycam --softness 40 --shutter 0`. These launch overrides set an initial value across the lenses. Choose 0–100 for softness and 0–360 degrees for motion. Both work on Fast and with temporal antialiasing disabled.

The motion pass reconstructs travel from depth and the previous camera transform. It rejects samples across depth boundaries and suppresses exposure across cuts or in still captures. Mounted views integrate rotation only, which keeps the cabin steady during accelerated journeys. Motion of a passing vehicle has no independent velocity buffer. The HUD is drawn last.

## GPU features

Harbour runs on OpenGL 3.3 and WebGL 2. The game and the showcase use the engine's own temporal reconstruction. They require no NVIDIA libraries and use no generated intermediate frames.

I checked [NVIDIA's DLSS 5 developer notes](https://developer.nvidia.com/blog/whats-new-for-game-developers-dlss-5-with-3d-guided-neural-rendering-nvidia-ace-updates-and-new-rtx-kit-capabilities) and the [Streamline integration guide](https://github.com/NVIDIA-RTX/Streamline/blob/main/docs/ProgrammingGuide.md). DLSS 5 enhances one rendered frame at a time using colour and engine motion vectors on supported RTX hardware. [Multi Frame Generation](https://developer.nvidia.com/rtx/dlss) is a separate feature. The documented native integration paths use Windows graphics APIs or Vulkan. There is no documented drop-in path for the game's GL contexts. A future implementation needs a compatible native rendering backend, motion vectors for moving geometry, an isolated pre-HUD colour buffer and testing on supported hardware.

## Light transport and distance

The [rendering notes](realism.md) explain the street and shop irradiance grids, exposure, reflection limits and distance budgets. The [route guide](walks.md) lists reproducible views across both shores and the command for the short walk.

## Make a still

Press H to hide the interface and **F12** to write a PNG under `shots/` in the native game. For a JPEG use `--capture name.jpg`. To reproduce a precise image from the repository root, try the following commands.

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

Options before the output path configure the replay. Arguments after the separator configure the game. Use `--hud` to include overlays. The tool streams the native frame buffer to the encoder, mixing 48 kHz stereo samples directly from the game. Use `--fps 24`, `--fps 30` (default) or `--fps 60`. These settings produce 2,000, 1,600 or 800 stereo sample pairs per frame. The simulation runs at a fixed 120 Hz during recording, which can take longer than real time. The [51.5-second walk](walks.md#record-the-walk) uses the normal game mix. The [two-minute film](one_frame.md) adds a dedicated score and lens treatment. See also the [five-minute film](film.md). For a performance measurement use `--benchmark 180` or `--benchmark-walk 180` in the game and check the reported average and 95th percentile frame times.

Supply `--track path.txt` for per-frame controls. Each nonempty line specifies forward, strafe and vertical input in the range from −1 to 1, yaw and pitch deltas in radians, and a string of keys. Use a dash for no keys. S means sprint, Q super sprint, J jump and C crouch. E, X, G, F, T, B, 2, N, V, H and M trigger the corresponding game action on that frame. Lines starting with a hash are comments. Optional fields after the keys specify the field of view, then a world position for controlled drone flights. A position requires drone mode. Track length determines movie length.
