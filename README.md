<img src="assets/icon.svg" width="64" height="64" alt="">

# Harbour 香港

[Play hongkongtwinthegame](https://hongkongtwinthegame.elmeriniemi.com/) · [Windows compatibility mode](https://hongkongtwinthegame.elmeriniemi.com/?safe=1) · [Start at Macchina](https://hongkongtwinthegame.elmeriniemi.com/?place=macchina&enter)

A first-person, seed-driven Hong Kong city and MTR explorer. Walk a street, explore a building floor by floor, ride a train, drive across the harbour or fly over it. The native C++17 client loads compact geographic data offline and builds nearby scenery while you move.

Start on a rainy night in Mong Kok. Press **1** to walk at 1.6 m/s or switch back to the original 3.85 m/s jog. **B** cycles cameras. Approach a [shop](docs/retail.md) to open the glass door, or select **Doors Use** in settings and press **E**. **H** hides the HUD.

Take the [Star Ferry](docs/surface_transit.md#ferries) with **Y → 5**, choose **STAR** and press **Enter**. Walk the deck, try **T** for a faster crossing, then use **L** and search **Ozone** to see the [harbour lights](docs/skyline.md) from the [ICC terrace](docs/ozone.md). The [route guide](docs/walks.md) includes the two island sailings, hill paths, public stairs and playable locations from [One Frame Ahead](docs/one_frame.md).

Open **Harbour-Walks.html** beside the offline browser game. Start over Victoria Harbour at blue hour, ride the upper deck on Nathan Road or walk from the cool streetlights to Lan Kwai Fong. In a native build, use `--scenes` to list the same 33 starts or try `--scene uphill`. The [lighting and performance notes](docs/realism.md) explain the quality settings and measured limits.

For the offline collection, extract **Harbour-Collection.zip** into one folder. Open **One-Frame-Ahead.html** to watch the original two-minute film or the separate gameplay walk. **Explore this scene** takes you to the matching location in the guide. The Film tab selects warm 35 mm. Open **Star-Ferry-Comparison.html** to compare Fast, High and Ultra as the ferry leaves Central.

![Twenty views captured from the game](data/places.jpg)

Press **P** to visit the four places featured in the [30-second promo](docs/promo.md). Look up at the screens in [Lan Kwai Fong](docs/lkf.md), cross the forecourt at [Times Square](docs/times_square.md), follow the lanterns down [Temple Street](docs/temple_street.md) or head up to the courts at [Choi Hung Estate](docs/choi_hung.md).

## Start on Linux

For the portable Linux archive, extract the whole folder and start **Play** inside it. The [Linux package guide](docs/linux.md) covers runtime dependencies and building a portable archive from source.

You need a desktop session, an OpenGL 3.3 driver, CMake 3.18+, a C++17 compiler, SDL2, GLFW, GLM and GLEW. On Debian or Ubuntu, install the development packages once. The second command builds the game and launches it.

```sh
./tools/install-linux.sh
./play
```

All runtime assets are under `data/`. There is no map service, API key, Python environment, or external game engine required to play. The game expects the project root as its working directory. The launcher handles that automatically.

## Windows x64

Extract the entire Windows package, then open `Harbour.exe` inside the extracted folder. Keep the data folder beside the program. See [Windows builds and controls](docs/windows.md) to make the package from source.

## Phone and tablet controls

[Play in your browser](https://hongkongtwinthegame.elmeriniemi.com/). Turn the device sideways for a wider view. Touch devices default to Fast with adaptive resolution. The city still needs WebGL 2 and a substantial initial download, so start on Wi-Fi if possible.

- Move with the left stick and swipe the scene with your other thumb to look. Push past the rim to sprint and farther to boost. Tap **Jump** or hold **Slide** while sprinting.
- The gold button changes as you approach doors, train platforms and the McLaren at Macchina. Tap **…** for walking pace, camera modes, drone flight, floor controls and transit.
- Aboard a ferry, tap **Rail**, **Wake** or **Deck** to move between views. Tap **Speed up** to advance the timetable. On a rainy bus or tram, **… → Focus rain** moves focus to the drops on High and Ultra.
- In the car, steer with the stick, hold **Gas** to accelerate and hold **Brake** through a stop to reverse. Tap the camera icon to change view. In drone mode, hold **Rise** or **Down** and tap **Land** to return.
- Tap the folded map or train icon to search in English or Chinese. Drag to pan, pinch to zoom, then use **Guide** for directions or **Go** for fast travel. The back arrow returns to the previous screen.

On a device with a mouse and touchscreen, use [touch controls](https://hongkongtwinthegame.elmeriniemi.com/?touch=1) or [mouse and keyboard](https://hongkongtwinthegame.elmeriniemi.com/?touch=0) to override automatic detection.

## Offline browser build

With Emscripten, GLM, CMake, Ninja and Python 3 installed, run the following command from the project root.

```sh
./tools/build-web.sh
python3 tools/walks.py
python3 tools/package-browser.py
```

Open `dist/Harbour.html` in a desktop browser with WebGL 2 and hardware acceleration. It contains the same C++ game and compact world database. It works directly from disk. Allow enough memory to unpack the data. Use the seed and quality controls on the launch screen, then click to capture the mouse. The browser may reserve Esc for releasing the pointer. Click the scene to resume looking around. On supported hardware the renderer preserves highlights in a floating-point scene buffer and tone maps to the browser canvas. Sound uses Web Audio.

The default **Auto** setting selects a preset from the active GPU and starts adaptive resolution with a 30 fps target. To lock in the highest detail with automatic resolution, append `?quality=3&scale=auto`. The launcher and **Esc → Graphics** also offer manual presets. If the scene fails to open, append `?safe=1` to the game address, or use `&safe=1` after existing options. This starts Fast with a smaller canvas and adaptive resolution. After a graphics reset the game automatically retries once using those settings and your selected starting point and seed. Click the scene to restore sound and mouse control. If graphics stop again, open **Graphics details → Copy details**. The report stays on your device until you share it.

On Windows the street opens with simpler materials while the browser prepares extra detail. You can move immediately. If the driver stalls, reload the same tab or open [quick shader mode](https://hongkongtwinthegame.elmeriniemi.com/?shaders=quick). This keeps your graphics preset and skips the large shaders. Windows browsers without parallel linking keep the simpler materials by default. See [shader startup and overrides](docs/rendering.md#browser-shader-startup).

The launch screen includes all 98 stations. Choose an arrival on a platform, on the street or at a named exit. Try `?station=CEN&plan`, `?station=SYP&exit=A2`, `?locate=Central%20J3`, `?directions=Macchina&via=mtr`, `?place=train&seed=3001&quality=1`, `?find=Mikiki`, `?place=macchina&enter`, `?place=wheel&ride`, `?weather=4` or `?mute`. A separate multi-file Emscripten build is under `build-web/`. The standalone HTML uses the output of that build and includes its JavaScript, game data and WebAssembly module.

The second command produces `dist/Harbour-WebGL.zip` with the standalone game, instructions, checksums and credits. To verify an existing archive against the HTML and documentation, use `python3 tools/package-browser.py --verify`.

### Play from another device

For a permanent address, the [Cloudflare deployment guide](docs/cloudflare.md) packages the game for `hongkongtwinthegame.elmeriniemi.com`. It serves the same WebGL build as static files. Players do not need access to this repository.

For a temporary session, run `python3 tools/serve-web.py build-web --port 8432` after the web build. It prints a loopback URL with a random path. To share the game with another device, you can run `cloudflared tunnel --url http://127.0.0.1:8432` and append that complete path, including the final slash, to the HTTPS hostname. Anyone with the full link can fetch the game. Stop both processes when finished. Use an authenticated host for restricted distribution.

For a playtest with several builds, pass `--live` to the loopback host on a system supporting SIGHUP. After a successful web build, send SIGHUP to the server process. The header displays the active client digest. Refresh to load it. One previous version remains available for players already downloading the game. With `--guide dist/Harbour-Walks.html`, the header also links to the offline walk selector.

The server reads only the compiled browser files at startup. It serves the world data in 4 MiB blocks with retry and browser caching. Allow about 260 MB for the first visit. The client verifies downloaded blocks and retries interrupted transfers. After loading, simulation and rendering run on the player's device. Use a desktop browser with WebGL 2 and a keyboard and mouse. Append `?quality=0` for Fast or `?place=macchina&enter` to visit the café first.

## Explore

| Controls | Action |
| --- | --- |
| Mouse and WASD | Look and move |
| 1 | Toggle jog and walk |
| 2 | Change focus between the street and a wet passenger window on High or Ultra |
| Shift, Q | Sprint, super sprint |
| Space, Ctrl or C | Jump, crouch or slide |
| E | Enter a building, use a lift, board or leave a stopped service |
| Page Up, Page Down | Change floor in a building |
| X | Change line at a shared stop, sit or stand in a carriage, on a ferry, at a café or in Ozone |
| L | [Find a building](docs/directory.md) by name, address, shop, BuildingID or part number |
| M or Tab | [Open the city map](docs/atlas.md) to search, preview directions, drop pins or fast travel |
| K | Open the MTR map and pick a departure platform |
| Y | [Transit planner](docs/surface_transit.md) for tram, Light Rail, green minibus, double-decker and ferry services |
| I | Inspect the local station or building floor plan and choose a walking guide |
| Ctrl+Enter or Cmd+Enter | Start waypoint guidance from the city map, or plan a ride from the rail map |
| Z, O | Change minimap range, switch between heading up and north up |
| J | Cancel a waypoint, rail journey or walking guide |
| U | Call or park the [McLaren](docs/driving.md) after discovering it at Macchina |
| W/S, A/D, Space, C while driving | Accelerate or brake, steer, handbrake, cycle camera |
| P | Pick a starting view, including malls, homes, offices and trails |
| T | Wait for a service or change the speed of a ride. Open-water crossings accelerate up to 48× |
| G | Show or hide a route to a departure platform, exit or nearby station |
| R | Leave a building or return to the nearest station street |
| F | Launch the drone or return to your original position |
| Space and Ctrl in flight | Ascend and descend |
| B | Cycle Eyes, Camcorder, Body cam and warm 35 mm film. Esc adjusts softness and motion blur per lens |
| Mouse wheel or [ and ] | Adjust vertical field of view |
| V, N | Change weather, toggle audio |
| H, F3, F11 | Hide the interface, view performance, toggle fullscreen |
| F12 | Save a PNG screenshot in the native game |
| Esc | Change seed, weather, camera sway or graphics. **Auto 30** adapts scene resolution to frame time |

Open **M** and type **Central**, **中環**, **SYP A1** or **Sai Ying Pun A2**. Select an exit or inspect its floor plan. **Directions** previews the trip. Select a step to locate it, then use **Start guidance** to follow it. **Set waypoint** starts guidance directly. The star saves a place in your local profile. Click the map to select a building or drop a pin. Use the travel buttons to jump there.

The **K** rail map supports dragging, wheel zoom, search and platform selection. Use Enter for the selected platform and Shift+Enter for the station entrance. Select a destination to see a highlighted route, an estimated time in the simulation and the changes. Ctrl+Enter starts a guided ride. In a station or train it continues from where you are. Elsewhere it starts at the entrance of the nearest station, sometimes on a footbridge or in a terminal passage. Follow the route dots, use T to wait, and press E when the train doors open. The guide names your stop and shows how to change platforms. Press G to restore the path, or J to stop guidance.

Press **Y** and choose **Light Rail → 761P → Visit stop** to start at Yuen Long. **T** waits for the vehicle and **E** boards it. Or pick **Drive**. **W** accelerates, **S** brakes, **E** works the doors when stopped and **U** lets you out. Buses follow the route until you steer with **A/D**. [Transit directions](docs/surface_transit.md) also appear on the city map when a direct ride connects the walks at both ends.

Open **P → Observation Wheel** and press **E** to enter a cabin. Look around as it climbs. **T** switches to 12× speed. **E** advances to the pier and lets you out. In the building finder, **Enter** takes you inside, and **Shift+Enter** goes outside.

At [Macchina](docs/macchina.md), walk in directly from Gloucester Road. Approach the red and white car and press **E** to drive. From **M → Drives**, pick a northbound or southbound route through one of the [three harbour crossings](docs/road_tunnels.md).

On Gloucester Road you can drive over or under the [flyover](docs/streets.md#flyover-joins-and-clearance). A slow bump against a lamp stops the car. A faster hit can [knock it down](docs/driving.md#roadside-impacts), and you can push the fallen lamp again. Damaged street fixtures stay down until the game restarts.

For other buildings, approach the façade. Face it and press E. Exit via the marked door or use R. The yellow L on the floor map indicates a lift.

## Reproduce a view

```sh
./play --seed 852 --place braemar --weather 1
./play --station MOK --street --to OCP
./play --station SYP --exit A2 --guide --quality 3
./play --station SYP --exit A1 --guide --quality 3 --auto-scale
./play --station CEN --floor-plan
./play --surface lrt-761p-1 --surface-drive
./play --surface tram-kt-skw-1 --surface-stop 12 --surface-to 17 --surface-ride
./play --station SYP --exit A1 --directions "Central J3" --via-mtr
./play --place macchina --enter
./play --place macchina --enter --drive-route west-n --weather 2
./play --find "181-185 Gloucester Road" --directory
./play --find "Pacific Coffee"
./play --place wheel --weather 2
./play --wheel 208 --weather 2 --yaw 2.588 --pitch .064 --fov 68
./play --place mikiki --floor 1
./play --station MOK --line TWL --platform 2 --dwell 5
./play --station MOK --line TWL --platform 2 --ride 42 --seated
./play --place peak --no-hud --capture /tmp/peak.png
./play --scene nathan --film80 --quality 3 --auto-scale
./play --scene uphill
./play --place seven --walk --bodycam --quality 3 --auto-scale
./play --place mong-kok --weather 5 --film80
./play --surface ferry-star-1 --surface-ride --surface-time 230 --weather 0
./play --place ozone
./play --quality 0 --size 1280 720 --benchmark 120
./play --quality 0 --size 1280 720 --benchmark-walk 180
./play --help
```

A place selects an atmosphere and a camera position. For exact coordinates, use `--ground X Z YAW PITCH` or `--at X Y Z YAW PITCH`. The game uses metres east, up and south relative to the Hong Kong 1980 grid at 835000 E, 820000 N. Angles are in radians. A seed fixes the generated details for a given data snapshot. Use the same view, time, weather and quality for a visual comparison. Rendering can vary across drivers.

On a high-density display, try **Esc → Auto 30** or append `?quality=3&scale=auto` to the browser address. **Scale** selects a fixed resolution while keeping the detail of the chosen preset. The map and interface remain at the full game window resolution. Use Fast if the scene is still slow.

[One Frame Ahead](docs/one_frame.md) documents the 720p24 story, stereo score and local player. The [gameplay walk](docs/walks.md#record-the-walk) covers the street, shop, stairs, escalator, ferry and Ozone at 1080p30. The [departure comparison](docs/realism.md#reproduce-the-checks) uses 18 matched captures. Once those files and the browser edition are in `dist`, run `python3 tools/package-collection.py` to build the complete local archive.

See [camera, temporal sampling and recording](docs/rendering.md) for still and stereo movie commands. The [five-minute film guide](docs/film.md) reproduces the 1080p24 showcase from control tracks and an original score.

After rendering the shots and score, run `python tools/short.py` for the separate 44-second gameplay cut. It uses the original lossless shots, a new mix and captions for muted viewing. Use `python tools/short.py --check` to decode the result and measure both duration and audio levels.

## Tests

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel 3
ctest --test-dir build --output-on-failure
```

For a pixel comparison of direct and repeated visits at every quality setting, run `xvfb-run -a python3 tests/replay.py` after building the native game. This also checks that changing the seed changes the view.

The CPU checks exercise station floor support, routes, trains, bogie and coupling geometry, interior generation, trails, façade layouts, bilingual street plates, surveyed paving and crossings, bridge elevation, street arrivals, platform signs, passengers, vehicles and marine routes. On a headless Linux machine with Xvfb and Mesa, prefix the game command with `xvfb-run -a`. Software rendering can be substantially slower than a discrete GPU. Fast and Balanced render at reduced internal resolution. The HUD stays at window resolution.

## Coverage and limits

The world uses 1:1 horizontal scale. A measured footprint can contain a procedurally furnished building. The database contains 280,434 building parts.

The pack covers 98 rapid-transit stations on ten MTR lines, with 26 directional service patterns. Rail paths follow OpenStreetMap relations, matched to station geometry and platform observations. Interstation elevation, rolling stock, service frequency and travel times are simulations. The game does not model live departures, provide journey advice, or operate every light-rail or bus service.

The [surface transit feed](docs/surface_transit.md) includes 50 directions with 1,068 stop calls. Island trams, New Territories Light Rail, selected bus routes and three passenger ferries run on simulated offline timetables.

The game combines OpenStreetMap with 652 matched Lands Department venues. The indoor pack has 23,146 mapped room outlines on 5,465 building-part floors. Surveyed floor shapes and mapped shop observations take precedence where available. Entry points, shop allocation, unknown heights, interiors, furniture, pedestrian movement and traffic can be approximate. Entering buildings and switching their floors loads a local plan. Not every mapped part has an accessible approach. Photographic materials, real landmarks and procedural details coexist with simplified distant buildings. The model is for exploration and should not be used for navigation.

See [data sources and rights](docs/sources.md), [building interiors](docs/interiors.md), [public indoor surveys](docs/venues.md), [streets and bridges](docs/streets.md), [shops and façades](docs/facade.md), [hiking terrain](docs/nature.md), [aerial imagery, gardens and the waterfront](docs/landscape.md), [residential estates](docs/estates.md), [station approaches](docs/entrances.md), [stairs and footbridges](docs/walkways.md), [Ultra storefronts](docs/ultra_street.md), [station interiors](docs/fitout.md), [track and service geometry](docs/services.md), [sound](docs/sound.md), [commuters](docs/citizens.md), [vehicle models](docs/mobility.md), [traffic and crossings](docs/traffic.md) and [the racing café](docs/macchina.md).

© [OpenStreetMap contributors](https://www.openstreetmap.org/copyright). Geographic data also supplied by the Lands, Highways and Transport Departments, Government of the Hong Kong Special Administrative Region, MTR Corporation and Wheels Transit.
