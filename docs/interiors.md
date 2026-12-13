# Building interiors

## Entering and leaving

On foot or on an elevated walkway, face a façade within 3.45 m and press E. A station action takes priority when the same key can operate a nearby lift or train. Use Page Up or Page Down to try another floor, including a basement where applicable. E at the lift cycles floors. The marked exit restores your previous exterior position. R leaves immediately.

`Interiors` keeps one active building and floor while the exterior scene stays loaded. The current floor has its own layout, visitor animation, collision checks and movement. A cached reverse search guides the walker toward the lift and exit. On leaving or travelling to another place the game drops that layout. The same seed, data and floor regenerate it.

## Source data and generation

The extractor reads the local Geofabrik Hong Kong extract dated 2026-12-12, © OpenStreetMap contributors, ODbL. It also reads the existing `blocks.hk` derived from the game’s Lands Department, HKSAR Government and OSM building data. Keep the [source credits and data notices](sources.md). The optional CSDI indoor network examined here primarily describes public transit circulation. No station routes are projected into shops or homes.

Run from the project root after regenerating the building pack. This command writes only `data/indoor.hk`.

```sh
PYTHONPATH=tools .venv/bin/python tools/interiors.py
```

The optional `--cache` flag reuses a development-only pickle in `raw/interiors-test`. Use a normal run after a source or parser change. The 2,075,547-byte pack attaches records by tile, block ID and footprint anchor. The current snapshot includes 497 room polygons on 72 floors of individual building parts, 14,799 tenant points, 4,169 openings, 1,578 paths, 96 hall polygons, 263 lift points, 35 level outlines and 33 wall pieces. These are retained observations, including repeated levels. A tenant point does not imply a known shop boundary.

Mapped level outlines, walls, rooms, passages and entrance points guide the layout first. A partial wing outline cannot hide other mapped rooms. Mapped room doors take priority when they face usable space. Containing units and remaining suitable bays receive named tenants. A mall can also import mapped upper floors from a matching overlapping tower. A hash of the game seed, building or feature, floor and slot determines missing details. Building uses include homes, offices, malls, individual shops, hotels, schools, clinics and workshops. Mixed-use blocks can switch from retail to homes or offices upstairs.

One active floor holds its layout and collision index. Connectivity checks can open passages and clear obstructing fittings. Furniture, signs, lamps and close detail are compiled into 9 m cells on demand. The shell, simplified neighbouring buildings and partition clusters persist for the current scene. Quality zero skips the extra transparent layer, reduces lights and draws close furniture. The shared glyph atlas determines which sign lines can be shown.

## Verification

Run the independent executable from the project root. It does not change the main executable or regenerate any source pack.

```sh
mkdir -p raw/interiors-test shots
g++ -std=c++17 -O2 -Ithird_party -Isrc -o raw/interiors-test/test tests/interiors.cpp src/images.cpp -lglfw -lGLEW -lGL -lSDL2
raw/interiors-test/test --mapped --audit --world
xvfb-run -a raw/interiors-test/test --capture --benchmark 12
```

Without arguments the test uses six real street entries, checks eight floors including a basement and a podium, walks a route, exercises sprint and collision, changes floors and checks repeatability with a changed seed. It also checks the pack-free fallback and generated hotel, clinic, school and industrial programmes. `--mapped` checks every floor with retained room polygons. `--audit` independently floods a deterministic sample of ground floors, skipping very large footprints in the fine flood. `--world` builds the ground floor of every block part and checks its spawn and any generated lift. `--capture` writes nine `shots/interiors-*.png` files, including a residential lift landing. `--benchmark N` times N warm frames per view at 742×445 and 1280×768 with GL completion and checks geometry, cache reuse and GL errors. It excludes floor generation, the HUD and external simulation.

On the supplied snapshot, the six-site run checked 584 room approaches. All 497 mapped polygons were retained. The independent audit checked 11,053 room approaches across a sample of 1,992 ground floors with no failures. The full pass found valid spawns in 280,434 ground-floor parts. Of these, 758 had no freestanding furniture. The slowest ground-floor plan took 61 ms in the optimized run. AddressSanitizer and UndefinedBehaviorSanitizer passed the mapped and sample checks.

The 12-frame llvmpipe run measured 43.4–86.5 fps at quality zero and 12.1–23.3 fps at quality two across the nine views. Quality two submitted 12,843–83,111 triangles and 19–59 draw calls. These are isolated software-renderer results. Use the lower preset for a 30 fps target on this machine. The GL test also traverses a route in Mikiki with camera changes to exercise streaming.

The following positions open near example doors. Press E and use Page Up or Page Down for the indicated floor.

| Place | Arguments | Example |
|---|---|---|
| Mikiki | `--ground 3406.1426 -1662.5394 -2.0074 0` | G/F and 1/F, 47 and 37 mapped rooms |
| Dragon Centre | `--ground -462.1935 -1384.6583 -2.4466 0` | 8/F, 82 mapped units including Curry Corner |
| Temple Mall South | `--ground 3041.2012 -2492.8489 -1.5977 0` | G/F and B1 |
| Central Government Offices | `--ground 56.1039 4277.0840 -1.3188 0` | 3/F workspaces and meeting rooms |
| Sincere House | `--ground 631.5806 -114.0911 -1.7624 0` | 1/F living spaces and bedrooms |
| Mong Kok New Town Mall | `--ground 492.0869 -120.7927 1.3824 0` | G/F retail |

## Limits

Street entry and floor changes are instant transitions. Any accessible facade can act as a portal. Window views use simplified neighbours. Each block part gets its own floor plan, so a valid spawn in every tested part does not prove a street route to every part. Tiny and narrow footprints may contain only an open space with wall details. Unknown levels, missing circulation, shop locations without boundaries, interiors and furnishing are estimates for the game. Some mezzanine and letter codes are normalized to integer floors. Large or intricate floors may pause on first entry while their connectivity is computed.
