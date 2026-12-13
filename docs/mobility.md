# Road vehicles and harbour traffic

The vehicle and marine models in `src/mobility.hpp` append directly to the streamed traffic mesh. The road scene uses `mobility::roadAtSpeed` to synchronize wheel rotation with speed. The harbour uses `mobility::marine` once per exterior frame.

The road loop owns paths, speed, spacing and visibility. Pass the centre of the tyre contact plane in metres, a forward direction, a stable unsigned 32-bit ID, camera distance in metres, game seconds and quality 0–2. A vertical component on the forward vector pitches the model onto the grade. A horizontal vector keeps it level. For the existing loop with a known constant speed, use `mobility::roadAtSpeed(carsMesh,p,d,vehicleKind,id,dis,time,quality,speed)` instead of `road` to match wheel rotation to travel in metres per second. The shorter call assumes 7.2 m/s. A stop-and-go simulation can pass cumulative metres as the time argument with speed set to 1.

| Kind | Model | Approximate body length × width | Height including equipment |
| --- | --- | --- | --- |
| 0 | Saloon, fastback, hatchback, SUV or people carrier | 4.08–4.84 × 1.71–1.88 m | 1.44–1.94 m |
| 1 | Red urban taxi with silver roof | 4.64 × 1.74 m | 1.72 m |
| 2 | Three-axle double-decker | 11.12 × 2.47 m | 4.50 m |
| 3 | Cream public light bus, green or red roof | 6.94 × 2.02 m | 2.81 m |

The traffic loop uses oriented vehicle bodies and the model lengths above when checking spacing. Transit vehicles have larger shadows and road-clearance bounds. The simulation runs small, seeded circuits. It does not reproduce real bus timetables or vehicle registrations.

## Geometry and cost

Car profiles set axle positions, arches, roof and screen rake. Rounded corners, crowned panels, recessed wheel wells, rotating alloy rims, lamps, plates, route displays and decals use geometry. The two nearest levels have transparent material 47 over the driver, seats and cabin. Buses also have left-side doors, partitions, handrails and ceiling lighting. More distant vehicles switch to opaque glazing, simplified wheels and emissive lamps. Only the two nearest levels submit road point lights. All four levels preserve the independent ID-based model and livery choices.

Boats use a separate four-level distance rule scaled by vertical field of view, hull length and quality. The renderer rejects underground views, the ocean slab, entire route bounds, then individual hulls using the existing camera and occluder tests. An inland view needs no terrain sampling, per-frame route allocation or map lookup. The packed tracks load once on first use. Water is at y = 0.69 m. A small heave, pitch and roll move the hull separately from the waterline. The wake samples earlier vessel positions and uses tinted soft alpha geometry from the existing contact-shadow material above the water. Navigation lights are emissive, with local point lights only on the closest boats. No shader edits or new texture units are needed.

## Where the boats go

The pack contains 33 vessels and six silhouettes. The green-and-ivory double-ended boats use separate parallel lanes on the Central and Wan Chai crossings to Tsim Sha Tsui. They slow on approach, pause and reverse without turning the hull. The other boats follow rounded circuits with a speed allowance for bends. Changing the seed shifts the entire hour-long traffic pattern together, preserving the separation computed at bake time.

| Source geometry | Use |
| --- | --- |
| OSM ways 224759247 and 4187007 | Two double-ended ferries on each crossing |
| OSM fairway areas 207927157, 207927155 and 207927150 | Mid-channel control points through Central, Hung Hom and Eastern Fairways for two tugs and two loaded coasters |
| OSM ways 1068558871, 1068265205 and 1448420601 | A red-sailed junk and two launches using portions of mapped water routes |
| OSM way 820333877 and the remaining way IDs in `tools/mobility.py` | Fast passenger catamarans and launches in the harbour, outlying islands, eastern and northern waters |

Route geometry is approximate. The bake smooths the source, keeps the longest clear run, offsets the lanes, then checks the actual packed chords against terrain, coast and pier masks at intervals of at most 5 m. The swept area includes a hull radius and a margin. For each boat the bake selects a phase with clearance over the entire hour, adding half a second of maximum motion per hull to the one-second separation checks. Hulls stay offshore and do not dock. Boat assignments, timetables, road destinations, markings and passengers are illustrative. This is a visual simulation for exploration.

## Regenerate and verify

The game needs only the supplied `data/mobility.hk` in addition to the base data. The offline build uses the same `raw/hong-kong-latest.osm.pbf`, `raw/city_ground.npy` and `raw/sea.npy` as the terrain tools. Use matching terrain and shoreline caches for the extract. The checked build used pyosmium 4.4.0, Shapely 2.2.0, NumPy 2.5.5 and pyproj 3.8.0, plus the project's `geo.py` and `shore.py` dependencies.

```sh
.venv/bin/python tools/mobility.py
sha256sum data/mobility.hk
mkdir -p raw/mobility-test
g++ -std=c++17 -O3 -DNDEBUG -Ithird_party tests/mobility.cpp src/images.cpp \
    -lGLEW -lglfw -lGL -o raw/mobility-test/check
raw/mobility-test/check --benchmark
```

The CPU test runs without a window. It checks mesh replay, spinning and stopped wheels, grade transforms, index bounds, normal validity, detail budgets, boat movement, seed changes, route clearance, terrain, transparent wake height and culling. The optional benchmark builds twelve road models and a harbour view together for 600 samples at each quality. It excludes stream upload, rasterization, the rest of the city and display timing.

A GCC release run in the shared Linux environment measured about 0.43, 0.56 and 1.01 ms per CPU build at quality 0, 1 and 2 respectively. The same run averaged 8,489, 10,491 and 20,787 submitted triangles including boxes and panes. The benchmark combines four kinds at 9–97 m with the harbour view even though these would normally be separate scenes. The hourly check found a minimum centre spacing of 11.31 m beyond the sum of the two nominal half-lengths at one-second samples. The maximum measured displacement over one second was 13.77 m.

The binary uses little-endian values. `HKM1` and a uint16 count precede each vessel's uint8 type, uint8 hourly cycle count, uint16 phase in seconds, uint16 knot count and float32 triples of east, south and normalized time. The checked pack is 68,076 bytes with SHA-256 `abce38425f9a630ddf892ad24cb91078a55370457bf1162aa9b68701c9fee832`.

After adding the hooks, reproduce the water views from the project root using the built executable. The two angles after the position give yaw and pitch in radians.

```sh
mkdir -p shots
xvfb-run -a ./build/harbour --no-hud --seed 852 --quality 2 --size 1200 760 \
    --place harbour --time 2 --weather 4 --fov 66 --capture shots/mobility-harbour.png
xvfb-run -a ./build/harbour --no-hud --seed 852 --quality 2 --size 1200 760 \
    --at 249 6 3081 -.127 -.066 --time 0 --weather 1 --fov 43 --capture shots/mobility-ferry.png
xvfb-run -a ./build/harbour --no-hud --seed 852 --quality 2 --size 1200 760 \
    --at 39 7 3475 -.45 .019 --time 0 --weather 4 --fov 43 --capture shots/mobility-junk.png
```

The following views use the original moving road loops with the ten-way mapping above, the supplied seed and the matching `traffic.hk` snapshot. They need no placement override. Run with `--seed 852 --no-hud --quality 2 --size 1200 760` and the options for the desired view.

| Subject | Extra command-line arguments |
| --- | --- |
| Taxi | `--ground 550.95 -105.91 5.508 -.135 --time 66.9295 --fov 43 --weather 1` |
| Double-decker | `--ground 414.51 -18.35 1.5726 .072 --time 6.6195 --fov 56 --weather 4` |
| Red minibus | `--ground 550.95 -104.88 -.641 -.047 --time 11.5 --fov 52 --weather 4` |

An Xvfb run of the full integration mirror with Mesa llvmpipe, three software raster threads and a 960 × 540 window rendered internally at 556 × 313 in Fast mode. With arguments `--no-hud --seed 852 --quality 0 --size 960 540 --time 2 --place harbour --benchmark 36` it averaged 31.4 FPS. The same run at `--place mong-kok` averaged 15.2 FPS. The mirror used a single-job CMake release build with `-O1 -DNDEBUG`. These figures include the rest of the city and are specific to the shared software renderer and project snapshot. No hardware-GPU rate has been verified.

For close road inspection the temporary mirror placed one vehicle at `db.floorPoint(c.eye+unit(horiz(c.dir))*offset,.074f)` with `forward(yaw)`. Use `--ground 545 -109 -.18 PITCH --fov 43 --time 2 --seed 852 --quality 2 --size 1200 760 --no-hud` and the values below. The placement override is confined to the mirror.

| Subject | Kind | ID | Offset | Vehicle yaw | Camera pitch | Weather |
| --- | --- | --- | --- | --- | --- | --- |
| Taxi | 1 | 551 | 5.3 | 2.45 | −0.14 | 1 |
| Double-decker | 2 | 23 | 12 | 3.52 | 0.053 | 4 |
| Minibus | 3 | 539 | 8 | 3.64 | −0.045 | 1 |
| Private car | 0 | 18 | 5.22 | 2.33 | −0.154 | 4 |

## Sources and rights

The route database is derived from © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright), [Geofabrik Hong Kong extract](https://download.geofabrik.de/asia/china/hong-kong.html), 12 December 2026, under the [Open Database License 1.0](https://opendatacommons.org/licenses/odbl/1-0/). The input PBF SHA-256 was `250f276cb5d546bf70b3e2e91f3ff299d759e5b0e9b9adfc5d950490c1a0c82c`. Keep the database attribution and source conversion tool with redistributed copies. The terrain clearance checks use the Lands Department, Government of the Hong Kong Special Administrative Region, terrain products described in [project sources](sources.md). The vehicle and boat geometry is original procedural work. Labels reuse the project's existing glyph atlas.
