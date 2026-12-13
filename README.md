<img src="assets/icon.svg" width="64" height="64" alt="">

# Harbour 香港

A first-person, seed-driven Hong Kong city and MTR explorer. Walk a street, enter a building, change floors, ride a train, or fly over the harbour. The native C++17 client loads compact geographic data offline and builds nearby scenery while you move.

![Sixteen views captured from the game](data/places.jpg)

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

## Offline browser build

With Emscripten, GLM, CMake, Ninja and Python 3 installed, run the following command from the project root.

```sh
./tools/build-web.sh
python3 tools/package-browser.py
```

Open `dist/Harbour.html` in a desktop browser with WebGL 2 and hardware acceleration. It contains the same C++ game and compact world database. It works directly from disk. Allow enough memory to unpack the data. Use the seed and quality controls on the launch screen, then click to capture the mouse. The browser may reserve Esc for releasing the pointer. Click the scene to resume looking around. The browser uses a standard colour buffer and queues stereo audio with Web Audio.

Optional URL parameters include `?place=train&seed=3001&quality=1`, `?weather=4` `?find=Mikiki`, `?place=macchina&enter`, `?place=wheel&ride` and `?mute`. A separate multi-file Emscripten build is under `build-web/`. The standalone HTML uses the output of that build and includes its JavaScript, game data and WebAssembly module.

The second command produces `dist/Harbour-WebGL.zip` with the standalone game, instructions, checksums and credits. To verify an existing archive against the HTML and documentation, use `python3 tools/package-browser.py --verify`.

### Play from another device

For a temporary session, run `python3 tools/serve-web.py build-web --port 8432` after the web build. It prints a loopback URL with a random path. To share the game with another device, you can run `cloudflared tunnel --url http://127.0.0.1:8432` and append that complete path, including the final slash, to the HTTPS hostname. Anyone with the full link can fetch the game. Stop both processes when finished. Use an authenticated host for restricted distribution.

The server reads only the compiled browser files at startup. It serves the world data in 4 MiB blocks with retry and browser caching. The first visit transfers about 241 MB. After loading, simulation and rendering run on the player's device. Use a desktop browser with WebGL 2 and a keyboard and mouse. Append `?quality=0` for Fast or `?place=macchina&enter` to visit the café first.

## Explore

| Controls | Action |
| --- | --- |
| Mouse and WASD | Look and walk |
| Shift, Q | Sprint, super sprint |
| Space, Ctrl or C | Jump, crouch or slide |
| E | Enter a building, use a lift, board or leave a stopped train |
| Page Up, Page Down | Change floor in a building |
| X | Sit or rise in a carriage or at Macchina |
| L | [Find a building](docs/directory.md) by name, address, shop, BuildingID or part number |
| M | Search the railway map by name or station code |
| Ctrl+Enter on the map | Follow a guided ride to the selected station |
| J | End trip guidance |
| P | Pick a starting view, including malls, homes, offices and trails |
| T | Wait for a train, or switch ride speed between normal and 4× |
| G | Show or hide a route to a departure platform, exit or nearby station |
| R | Leave a building or return to the nearest station street |
| F | Launch the drone or return to your original position |
| Space and Ctrl in flight | Ascend and descend |
| B | Switch between the natural view and an old camcorder |
| Mouse wheel or [ and ] | Adjust vertical field of view |
| V, N | Change weather, toggle audio |
| H, F3, F11 | Hide the interface, view performance, toggle fullscreen |
| F12 | Save a PNG screenshot in the native game |
| Esc | Open settings, change seed, view sway or rendering quality |

The map supports dragging, wheel zoom, search and platform selection. Use Enter for the selected platform and Shift+Enter for the station entrance. Select a destination to see a highlighted route, an estimated time in the simulation and the changes. Ctrl+Enter starts a guided ride. In a station or train it continues from where you are. Elsewhere it starts at the entrance of the nearest station, sometimes on a footbridge or in a terminal passage. Follow the route dots, use T to wait, and press E when the train doors open. The guide names your stop and shows how to change platforms. Press G to restore the path, or J to stop guidance.

Open **P → Observation Wheel** and press **E** to enter a cabin. Look around as it climbs. **T** switches to 12× speed. **E** advances to the pier and lets you out. In the building finder, **Enter** takes you inside, and **Shift+Enter** goes outside.

At [Macchina](docs/macchina.md), walk in directly from Gloucester Road. For other buildings, approach the façade. Face it and press E. Exit via the marked door or use R. The yellow L on the floor map indicates a lift.

## Reproduce a view

```sh
./play --seed 852 --place braemar --weather 1
./play --station MOK --street --to OCP
./play --place macchina --enter
./play --find "181-185 Gloucester Road" --directory
./play --find "Pacific Coffee"
./play --place wheel --weather 2
./play --wheel 208 --weather 2 --yaw 2.588 --pitch .064 --fov 68
./play --place mikiki --floor 1
./play --station MOK --line TWL --platform 2 --dwell 5
./play --station MOK --line TWL --platform 2 --ride 42 --seated
./play --place peak --no-hud --capture /tmp/peak.png
./play --quality 0 --size 1280 720 --benchmark 120
./play --quality 0 --size 1280 720 --benchmark-walk 180
./play --help
```

A place selects an atmosphere and a camera position. For exact coordinates, use `--ground X Z YAW PITCH` or `--at X Y Z YAW PITCH`. The game uses metres east, up and south relative to the Hong Kong 1980 grid at 835000 E, 820000 N. Angles are in radians. A seed fixes the generated details for a given data snapshot. Use the same view, time, weather and quality for a visual comparison. Rendering can vary across drivers.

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

The pack covers 98 rapid-transit stations on ten MTR lines, with 26 directional service patterns. Rail paths follow OpenStreetMap relations, matched to station geometry and platform observations. Interstation elevation, rolling stock, service frequency and travel times are simulations. The game does not model live departures, provide journey advice, or operate every light-rail or bus service.

The game combines OpenStreetMap with 652 matched Lands Department venues. The indoor pack has 23,146 mapped room outlines on 5,465 building-part floors. Surveyed floor shapes and mapped shop observations take precedence where available. Entry points, shop allocation, unknown heights, interiors, furniture, pedestrian movement and traffic can be approximate. Entering buildings and switching their floors loads a local plan. Not every mapped part has an accessible approach. Photographic materials, real landmarks and procedural details coexist with simplified distant buildings. The model is for exploration and should not be used for navigation.

See [data sources and rights](docs/sources.md), [building interiors](docs/interiors.md), [public indoor surveys](docs/venues.md), [streets and bridges](docs/streets.md), [shops and façades](docs/facade.md), [hiking terrain](docs/nature.md), [aerial imagery, gardens and the waterfront](docs/landscape.md), [residential estates](docs/estates.md), [station approaches](docs/entrances.md), [station interiors](docs/fitout.md), [track and service geometry](docs/services.md), [sound](docs/sound.md), [commuters](docs/citizens.md), [vehicle models](docs/mobility.md), [traffic and crossings](docs/traffic.md) and [the racing café](docs/macchina.md).

© [OpenStreetMap contributors](https://www.openstreetmap.org/copyright). Geographic data also supplied by the Lands, Highways and Transport Departments, Government of the Hong Kong Special Administrative Region, MTR Corporation and Wheels Transit.
