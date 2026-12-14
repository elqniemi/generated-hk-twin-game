# Driving the Macchina McLaren

Walk inside Café Macchina in Wan Chai and approach the red and white McLaren. That unlocks the road car for the local profile. Press **E** beside the exhibit to drive. The game places the driver on a clear street outside. The display stays in the café.

Press **U** on a street to call the car again. If it is parked beside you, you get back in. Farther away, the game searches for a fresh starting point. The city map also has a McLaren button for calling or parking the car. Open **M → Drives** to choose a crossing, reverse the direction or start a guided drive.

| Control | Action |
| --- | --- |
| W | Accelerate, or brake while reversing |
| S | Brake, then hold at a stop to reverse |
| A and D | Steer |
| Space | Lock the rear tyres with the handbrake |
| C | Cycle through chase, cockpit and nose views |
| Mouse | Orbit in chase view or turn your head in cockpit and nose views |
| M | Open the city map |
| Z and O | Change minimap zoom and orientation |
| H | Hide or show the HUD |
| R | Recover to a clear stretch of road |
| E or U | Park at low speed and get out |
| E | Get back into the nearby parked car |

Brake before a tight turn and add throttle as the car straightens. A brief handbrake pull rotates the rear. Release it and unwind the steering to settle the car. Rain reduces available grip. At a stop, parking looks for a clear place to stand beside the car, favouring the pavement. If both sides are blocked, move a little farther or recover to another street.

## Simulation

`Driving` in `src/driving.hpp` owns the car and its local contact map. The surrounding game owns discovery, saved progress, input bindings and menus. The car shares the player's position and heading for streaming, the map and spatial sound. The player uses street mode on the ground and road deck mode on a flyover.

- The road search tests the direction of one-way streets and favours the left lane. It checks clearance ahead and samples two seconds of ambient traffic for both a stationary car and a normal launch. If the search fails, the player remains in place.
- The simulation integrates longitudinal speed, lateral velocity, steering, yaw rate, load transfer and four suspension contacts in steps of at most 1/120 second. Steering lock changes with speed. The gearbox has six forward ratios and a short delay before engaging reverse. The car can slide, coast and reverse independently of the road centreline.
- A bounded neighbourhood of the existing offline map supplies road widths, deck profiles, building shells, bridge piers, street fixtures, fences, bank heights and traffic paths. A separate cache keeps collision checks available as the renderer streams tiles. The car can use a road shoulder, with more drag and less grip on rough ground.
- Ramps use the mapped deck height. Crossing under a flyover leaves the car on the lower road. A grade check at both axles guards against drops. Where the ground rises under a building, the car stops before reaching the underside. Parking also checks standing headroom. Some mapped roads intersect structures, and the car respects those solids. The [three harbour crossings](road_tunnels.md) have continuous road floors in both directions. Other hidden tunnel ways remain inaccessible. [Nearby drivers](traffic_player.md) slow down or queue behind the McLaren and resume as the lane clears. They stay in their lanes.
- Chase view adjusts for speed, slopes, passing vehicles, walls and overhead structures. It lifts when reversing to show the ground behind the rear wheels. Cockpit view shows a working wheel, hands, shift lights, speed in km/h, gear and engine speed in hundreds of rpm. The two mirrors share one rear camera. They show the loaded road, nearby buildings and following traffic at reduced detail. Nose view sits above the front suspension. Look offsets recentre after driving resumes.

The road model uses the existing [Macchina meshes](macchina-car.md). The display still uses the original single-mesh builder. On the road, separate buffers let the wheels spin, steer and move vertically. The steering wheel, hands, helmet, rear light, road shadows and fading skid marks use the same local chassis frame. Drawing multiple samples of a frame does not advance physics or lay extra tyre marks. No external model, sound file or network service is required.

## Integration

Include `driving.hpp` in the game's existing translation unit. Keep one `Driving` instance beside the walker. `start(city, player, time)`, `reset(city, player, time)` and `exit(city, player)` report success. `clear()` removes the active or parked car. `near(player.p)` tests for nearby parked re-entry.

While active, pass the game controls, simulation step, traffic time and rain amount to `tick(city, player, controls, dt, time, rain)`. Forward angular deltas in radians to `look(dx, dy)` and use `cycleView()` for chase, cockpit and nose. Set `camera(renderer.cam)` before beginning the frame. Call `draw(renderer, city)` just after drawing the outdoor city, including when on foot. The single-argument overload keeps the original glass in the mirrors for a scene without city geometry. On the street, `walk(city, player, controls, dt)` runs the normal walking update and keeps the pedestrian outside the parked car.

The game uses `DriveAudio` in `driving_audio.hpp` for engine harmonics, shifts, transmission whine, tyre slip, wind and impacts. Call `update(drive)` after simulation, including on foot, then `mix(dst, count)` after the city mix. The buffer contains `count` interleaved stereo frames at 48 kHz. Only atomic control values cross into the mixer. Synthesis also works on single-threaded WebAssembly.

## Verification

Run the tests from the repository root with a native CMake build and testing enabled.

```sh
cmake --build build --target harbour_driving harbour_macchina_car --parallel 2
ctest --test-dir build -R '^(driving|macchina_car)$' --output-on-failure
build/harbour_driving --all
```

The regression replays recorded keyboard inputs through a dry and a monsoon circuit of Wan Chai. Each run follows Gloucester Road, Stewart Road, Jaffe Road and Marsh Road back past the café. It checks gates, distance and impacts. Other checks cover sixth gear on North Lantau Highway, the Kowloon Park Drive flyover, a crossing under a deck, the low podium at Tai Wo Sports Centre, water and showroom exclusion, live traffic contacts, parked re-entry, walking around the parked car, the three views, frame grouping, sound and recovery. The extended run loads station entrances and checks street starts, parking, re-entry and two seconds of acceleration at every station.

The separate discovery check walks through the door from the street, unlocks the car, drives, parks, returns on foot, restores the profile in memory and calls the car again in Mong Kok. It also checks that standing outside the window leaves a new profile locked. It uses no graphics context and opens no save file.

```sh
c++ -std=c++17 -O1 -DNDEBUG -Isrc -Ithird_party tests/driving_discovery.cpp \
    build/libharbour_images.a -lGL -lGLEW -lglfw -lSDL2 -o build/driving_discovery
SDL_AUDIODRIVER=dummy build/driving_discovery
```

The same controls can drive the full game through its native recording reader. The first frame presses E at the café entrance. The example runs the wet lap and traces the streamed player position. Change `wet` to `dry` and weather 3 to weather 1 for the dry lap. Keep the 30 Hz recording rate and seed 852. The stride skips drawing intermediate frames while retaining every simulation step.

```sh
mkdir -p raw/drive-check
build/harbour_driving --track wet > raw/drive-check/lap.track
LP_NUM_THREADS=4 SDL_AUDIODRIVER=dummy xvfb-run -a build/harbour \
    --place macchina --enter --time 2 --seed 852 --weather 3 --size 640 360 --quality 0 \
    --film raw/drive-check/lap.track raw/drive-check/lap.pcm --film-fps 30 \
    --film-stride 120 --film-trace > /dev/null
```

To inspect the integrated cockpit and driving HUD in the native game, use a temporary batch session. This command enters the café before requesting the car. Batch mode leaves saved progress untouched. Use view 0 for chase, 1 for the cockpit and 2 for the nose.

```sh
mkdir -p shots
LP_NUM_THREADS=4 SDL_AUDIODRIVER=dummy xvfb-run -a build/harbour \
    --place macchina --enter --drive --car-view 1 --time 2 --seed 852 --mute \
    --size 1440 810 --quality 3 --weather 1 --samples 3 --capture shots/drive-game.png
```

For a separate native visual check, compile the small scene harness against the image library from the same build. The arguments select the output prefix, width, quality and sample count.

```sh
mkdir -p shots
c++ -std=c++17 -O1 -DNDEBUG -Isrc -Ithird_party tools/drive_capture.cpp \
    build/libharbour_images.a -lGL -lGLEW -lglfw -lSDL2 -o build/drive_capture
LP_NUM_THREADS=4 SDL_AUDIODRIVER=dummy xvfb-run -a \
    build/drive_capture shots/drive 1440 3 4
```

The harness uses the actual city and renderer for chase, cockpit, nose, front three-quarter, blue hour, parked, moving, braking, reversing and highway frames. It verifies that the mirror pass restores the viewport, framebuffer, texture atlas and main projection. It does not open a save or change discovery progress.
