# Commuters

`src/citizens.hpp` and `data/citizens.hk` are a matched pair. The runtime
uses the existing `Mesh`, `SHADOW`, `Camera`, `RNG` and stb zlib decoder.
All figures append to the caller's world-space dynamic mesh. People share
the existing material programs and require no additional draw call,
texture, sampler or vertex attribute.

## Runtime

The city populates walkable links and places passengers in the visible train cars. A passenger identity combines the service, run and car index. Generic platform queues are separate from riders. A local seeded stream chooses gait and phase before camera culling, so turning around does not change the remaining walkers. Interior visitors use the walking cycle and a separate standing animation for a shop worker.

The game reads the compressed `data/citizens.hk` pack. The two staff at [Macchina](macchina.md) also use the small `data/baristas.hk` motion pack, rebuilt with `python tools/citizens.py --baristas`. Their hands carry the cup and pitcher through an animated pour. The full scene uses one dynamic crowd upload, capped by distance and quality.

## Surface detail

The [character material include](../data/shaders/citizens.glsl) serves the
regular and Fast renderers, Macchina and Ozone. Each vertex retains its
three original coordinates in metres. The two UV components hold X and Y.
The remaining coordinate is centred in a two-metre interval in the unused
emission channel. The interval selects the cut and fabric. Checks, yokes,
shirt buttons, seams, knee folds and hair follow the limbs throughout the
animation. The shader filters repeated detail by projected pixel width.
Fast keeps the main patterns and trims and skips the relief normals and
individual beads of water.

The same rain rig carries a wet eight-panel umbrella. The upper side picks
up the sky and adjacent shop lights, and some of their light passes through
the cloth. The ribs stay opaque. The open canopy also shades the carrier.
These are material approximations. The cloth does not run a fluid or
fabric simulation.

## Placement and motion

* On the street, a nearby walker samples the footway at four points
  under each shoe. The solver preserves the original 1.30 m stride,
  tilts the soles with the pavement and bends the knees to reach it.
  A sharp kerb uses its higher edge for support. Soft contact shadows
  follow the planted feet. This work fades out before the distant mesh.
* In rain, the torso leans forward and the canopy rolls about the
  gripping hand. Once the original crowd has been selected, the posed rim
  checks nearby people, the player, fitted storefronts, sheltered walkways
  and pier approaches. Two umbrellas passing share the available space
  on either side of the midpoint. A tight space folds the ribs towards the
  shaft and rotates the grip. The clearance pass does not move pedestrians
  or change the crowd budget. It approximates covered areas from mapped
  decks and approaches and does not model every projecting street sign.
* The walker checks the local furniture index, shop returns and sliding
  tracks, passage barriers, nearby vehicles and the player's parked car.
  A short approach blends the sidestep into the original path. If there
  is no room to pass, the walker can wait near the obstruction. Where no
  safe position fits on the route, the renderer omits that figure.
  Walkers slow into the turn at path endpoints and retrace the same
  lateral track. The turn and sidestep depend on the simulation clock
  and observed surroundings, with no history buffer per pedestrian.
* [Street shop](retail.md) clerks share the two existing rigs. The arm
  solver uses the register dimensions to reach the scanner and keys.
  Café staff use the milk pitcher and cup animation.

* A seeded identity selects build, facial proportions, complexion, hair,
  glasses, outfit and luggage. The pose depends on the supplied phase
  or simulation clock. It has no accumulated state or wall-clock input.
* Each rig has four walking clips, two waiting clips, three seated clips
  and two standing handrail clips. The feet roll from heel to toe, the
  planted sole travels backwards at walking speed, and the arms reach
  independently for objects. Waiting riders shift weight, glance around,
  blink or scroll. Carried phones, totes, umbrellas and satchels have
  their own transforms. Seated riders omit backpacks.
* Carriage `+X` is right and `-Z` is forward. Local bench centres sit at
  ±2.16 and ±6.48 m. One or two riders occupy each of eight bench areas
  before culling. Seated riders face the aisle. Standing riders in grade 2
  grasp the upright 0.475 m along the car from their feet. Grade 1 uses
  the higher simple seats and free standing poses. Grade 0 is skipped.
* The centre of every bench remains reserved for the game's seated
  camera at lateral ±1.169 m. The camera also excludes nearby bodies
  and knees while the player walks. The aisle, doors and gangways stay
  open. No separate seated flag is required.
* Platform waiters face the screen walls from inside the platform.
  Floor bounds, columns, ramps, walls, ticket and lift areas, the camera
  and positions already in `drawn` exclude occupied spots. Accepted positions are
  appended to `drawn`.
* These are deterministic ambient actors. Boarding, collisions and
  individual trips are outside the simulation. A nearby actor may be
  culled when the player walks into its space or a nearer actor consumes
  the budget. The two source bodies remain recognizable at close range.

## Sources and bake

The source assets are the project's existing Innerscene
[Sam](https://www.innerscene.com/tools/library/3d-parts/relaxed-walk-sam-3d-person-animated-732f1206)
and [Maya](https://www.innerscene.com/tools/library/3d-parts/relaxed-walk-maya-3d-person-animated-2c6669a2)
adult MakeHuman rigs. Both files identify their source as CC0-1.0.
The generator checks the SHA-256 of both inputs before use. It reads
the bind meshes and skin diffuse maps directly. Poses, clothes variants,
accessories, eye geometry and motion are generated locally. No portrait,
personal likeness, third-party motion clip or runtime download is used.

Run the following from the project root if the two GLBs are missing.

```sh
mkdir -p raw
curl -fL https://www.innerscene.com/api/library/relaxed-walk-sam-3d-person-animated-732f1206/download -o raw/sam.glb
curl -fL https://www.innerscene.com/api/library/relaxed-walk-maya-3d-person-animated-2c6669a2/download -o raw/maya.glb
```

The packaged asset is sufficient for a normal build. To regenerate it
in an isolated Python 3.12 environment on Linux x86-64, use the tested
versions below. Blender is unnecessary.

```sh
python3.12 -m venv raw/citizens-env
raw/citizens-env/bin/python -m pip install numpy==2.5.5 scipy==1.18.1 Pillow==13.0.0 fast-simplification==0.2.0 embreex==4.4.0.post1
OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1 raw/citizens-env/bin/python tools/citizens.py
sha256sum data/citizens.hk
```

The supplied pack is 555,095 bytes. Repeated bakes on the test host
produced SHA-256 `f042a27ab6cabb00bb507c3bd9e1fa7d802ddc3c784423d384330d8ea14b1373`.
The little-endian `CTZ1` zlib stream contains two rigs, each with
25-joint transform samples and three indexed levels of detail. Each
vertex stores position, normal, baked diffuse and short-range occlusion,
a palette slot, two joint indices and one blend weight in 16 bytes.
The high-detail mesh is used within 4.8 m for walkers. Medium detail
ends at 13 m. Passenger thresholds are shorter and adjust with quality.

## Verification

```sh
cmake -S . -B build -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 1 --target harbour_citizens harbour
ctest --test-dir build -R '^citizens$' --output-on-failure
./build/harbour_citizens --network --profile
```

The CPU test needs no GL context. It checks mesh integrity, all clip
seams, planted soles after scaling, handrail contact, clothing diversity,
stable material coordinates, umbrella closure on all three mesh levels,
repeatability, seed changes, carriage transforms, aisle and door bounds,
player clearance, budgets and supported waiting positions at Mong Kok.
The optional `--network` sweep also checks every station and takes
standing and seated views at 20 points along each service's real route.
The sweep reports waiting positions and visible riders across the 98
stations and 26 services in the packaged network. The retail test adds
shop and vehicle clearance, a complete register cycle for each rig, close
umbrella passes and the transition between open and covered walkways.
The `--profile` option times repeated CPU mesh generation after warm-up.
It excludes upload and GPU rendering.

```sh
mkdir -p shots
export LP_NUM_THREADS=2
xvfb-run -a ./build/harbour --no-hud --mute --place mong-kok --weather 5 --capture shots/citizens-street.png
xvfb-run -a ./build/harbour --no-hud --mute --weather 5 --at 513.389 5.081 -21.837 -.093 -.163 --time 2.71 --capture shots/citizens-register.png
xvfb-run -a ./build/harbour --no-hud --mute --station MOK --line TWL --platform 2 --ride 42 --seated --capture shots/citizens-seat.png
xvfb-run -a ./build/harbour --no-hud --mute --station MOK --line TWL --platform 2 --ride 42 --capture shots/citizens-aisle.png
xvfb-run -a ./build/harbour --no-hud --mute --station MOK --line TWL --platform 2 --dwell 5 --capture shots/citizens-platform.png
xvfb-run -a ./build/harbour --no-hud --mute --weather 3 --ground 544.09 -76.05 -.171 -.19 --capture shots/citizens-rain.png
HARBOUR_PROFILE=1 xvfb-run -a ./build/harbour --no-hud --mute --quality 0 --ride 42 --benchmark 18 --size 960 540
LP_NUM_THREADS=4 xvfb-run -a ./build/harbour --no-hud --mute --quality 0 --ride 42 --benchmark 90 --size 960 540
```


## Performance sample

Native Release runs in the integration mirror took 0.36–0.42 ms
to generate four visible riders, 0.94–1.09 ms for 24 walkers at mixed
distances and 1.06–1.22 ms for six close walkers in rain. Each measurement
used 150 iterations and the default seed.

Under Xvfb with four llvmpipe threads, the 90-frame moving train run at
quality 0 averaged 37.6 fps at a 960 × 540 window (556 × 313 internal)
and 27.0 fps at a 1280 × 720 window (742 × 417 internal). With population
disabled in the same scene the corresponding averages were 38.8 and
28.6 fps. These software-renderer samples depend on host load. A steady
30 fps at larger sizes or on other hardware remains unverified.
