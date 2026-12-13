# Rail service and track geometry

Harbour runs 26 directional patterns across 98 stations on ten MTR lines. There are 304 service stops and 278 directed station-to-station trips. Several branches share a platform. Counting each line, station and platform number once gives 234 combinations. All times, dispatches and train movements are simulated offline.

## Try a ride

Start at Nam Cheong, Lai King, University or on a moving train. The examples assume the native executable is in `build/harbour`.

```sh
./build/harbour --seed 852 --station NAC --line TCL --platform 4 --dwell 5
./build/harbour --seed 852 --station LAK --line TWL --platform 2 --dwell 5
./build/harbour --seed 852 --station UNI --line EAL --branch RAC --platform 1 --dwell 4
./build/harbour --seed 852 --station TKO --line TKL --branch TKS --platform 1 --ride 44
./build/harbour --seed 852 --station MOK --line TWL --platform 2 --ride 44 --yaw -1.57
./build/harbour --seed 852 --station SUN --line TCL --platform 2 --ride 76 --yaw 1.57
./build/harbour --seed 852 --station LAK --line TCL --platform 4 --ride 53.1477
./build/harbour --seed 852 --station TAW --line EAL --platform 2 --ride 54.1768
./build/harbour --seed 852 --weather 1 --time 462.76831 --at -14600.89941 26.70232 -14258.28027 -1.37796 -0.08966 --drone
```

On foot, press **T** to advance to the approach and **E** to board when the doors open. A second wait while the doors are opening keeps that train. The next open or due service wins at a common boarding point unless you chose a particular departure on the map. Aboard, **T** toggles accelerated travel and **E** leaves at a stop. The last train stays open at its terminus until you get out. You can also walk toward an open doorway. The simulation interpolates the step into the nearest available car and preserves your view. Walk toward an open door to step back onto the platform. E can assist with a supported landing when the adjacent floor has a gap in its survey.

The map uses the directed service geometry. The in-car strip follows each pattern's own stop sequence. The LOHAS Park branch (`TKS`) continues beyond Tiu Keng Leng to North Point using the through OSM service. The operator CSV lists the shorter branch. East Rail includes Lok Ma Chau (`LMC`) and a Lo Wu variant via Racecourse (`RAC`) that skips Fo Tan. Racecourse is always available in this game. There is no event calendar, operating-hours model or live train feed in the client.

## Guided journeys

In the rail map, select a destination. **Trip** fits the route and **Fit** restores the whole network. **Ctrl+Enter** begins a guided trip. **Enter** and **Shift+Enter** retain instant platform and street travel. The on-screen instructions follow the current service, tell you where to leave the train and draw the path to the next boarding point. Press **G** to toggle the walking path and **J** to end guidance. Leaving the train early or staying aboard past the indicated stop recalculates the itinerary. At the final station, dots lead toward a mapped exit.

```sh
./build/harbour --station MOK --line TWL --platform 2 --map --to OCP
./build/harbour --station MOK --street --to OCP
./build/harbour --station MOK --line TWL --platform 2 --ride 39 --to OCP --seated
```

The planner in `src/journey.hpp` searches a graph whose vertices are directional service stops. It evaluates feasible downstream alighting points using the seed-specific headways, arrival and departure times, an estimate of walking distance and extra time for changing levels. A different direction or branch at a shared platform gets its own state. The estimate allows a minute for entry when starting outside a station. The walking guide uses the station’s full 3D pedestrian graph once its geometry is loaded. Estimates exclude the walk out of the destination station. Interchanges use a shared station code. Some real-world out-of-station walking connections can be faster. The game has no fare zones or operating hours.

`harbour_journey` checks all 9,506 ordered station pairs and 278 onboard next-stop routes on each of two seeds. Every scheduled boarding and exit must have a corresponding train with open doors. `harbour_arrivals` walks all 278 departing service choices from the 98 selected entrances. The movement checks use ten-centimetre walking steps and the mapped lift connections.

## Evidence and limits

* MTR Corporation Limited supplies the [line and station dataset](https://data.gov.hk/en-data/dataset/mtr-data-routes-fares-barrier-free-facilities). The [operator CSV](https://opendata.mtr.com.hk/data/mtr_lines_and_stations.csv) checked on 13 December 2026 UTC was byte-identical to the local input. Its SHA-256 was `e0e781152e2e6c5f6d7763262acbae76577b71ca4c66b4b7b72a97252175e0c3`.
* © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright). The [Geofabrik Hong Kong extract](https://download.geofabrik.de/asia/china/hong-kong.html) had replication timestamp `2026-12-12T21:21:21Z` and SHA-256 `250f276cb5d546bf70b3e2e91f3ff299d759e5b0e9b9adfc5d950490c1a0c82c`. The converted and modified rail database is available under the [Open Database License 1.0](https://opendatacommons.org/licenses/odbl/1-0/). Keep these notices, the [project credits](sources.md) and the conversion source with redistributed data.
* The **Lands Department, Government of the Hong Kong Special Administrative Region** supplies [3D indoor maps](https://data.gov.hk/en-data/dataset/hk-landsd-openmap-3d-indoor-map), the [indoor pedestrian network](https://portal.csdi.gov.hk/geoportal/?datasetId=landsd_rcd_1742809197336_78665), [3D-BIT00](https://data.gov.hk/en-data/dataset/hk-landsd-openmap-development-hkms-digital-3d-bit00/resource/678ff128-5a85-4268-9f4f-986c174894d1) and the [5 metre digital terrain model](https://www.landsd.gov.hk/landsd_psi_data/SMO/data/Whole_HK_DTM_5m.zip). The rail build reuses the project's converted floors and adjusted city terrain. [Wheels Transit](https://github.com/wheelstransit/mtr-platform-exits-crawler) compiled platform observations from CSDI and publishes its crawler under the Unlicense. The NetWeevil Hong Kong tutorial informed the initial workflow. Public inputs retain the source acknowledgements and applicable [DATA.GOV.HK reuse terms](https://data.gov.hk/en/terms-and-conditions). This independent game modifies the data and carries no official endorsement.
* A check of the [MTR Next Train dataset](https://data.gov.hk/en-data/dataset/mtr-data2-nexttrain-data) on 13 December 2026 UTC covered 121 line/station pairs, with 220 distinct departure directions after collapsing branches. The reported platforms included 214 modelled choices. Four differed and both Racecourse directions lacked a valid prediction. This observation is a spot check. No departure snapshot or schedule archive is shipped.

The observation supported platform 1 at [Po Lam](https://www.mtr.com.hk/archive/en/services/layouts/poa.pdf) and [AsiaWorld-Expo](https://www.mtr.com.hk/archive/en/services/layouts/awe.pdf). At [Airport](https://www.mtr.com.hk/archive/en/services/layouts/air.pdf), predictions listed 1/3 and 2/4. The model opens one side per direction, 1 toward AsiaWorld-Expo on the 16.95 m floor and 2 toward Hong Kong on the 12.15 m floor. These elevations come from indoor floor records. The same floor and direction checks distinguish the Airport Express sides at Tsing Yi, platform 1 toward Lo Wu or Lok Ma Chau at [University](https://www.mtr.com.hk/archive/en/services/layouts/uni.pdf), and the outside Admiralty-bound face of the 3/4 island at [Tai Po Market](https://www.mtr.com.hk/archive/en/services/layouts/tap.pdf).

| Departure direction | Model | Observed | Interpretation |
| --- | --- | --- | --- |
| [Fo Tan](https://www.mtr.com.hk/archive/en/services/layouts/fot.pdf) toward Admiralty | 4 | 3 | Retain the mapped through track. |
| [Lok Ma Chau](https://www.mtr.com.hk/archive/en/services/layouts/lmc.pdf) toward Admiralty | 2 | 1 | More than one terminal road is available. |
| [Lo Wu](https://www.mtr.com.hk/archive/en/services/layouts/low.pdf) toward Admiralty | 4 | 1 | The simulation uses a fixed road for this direction. |
| [Yau Tong](https://www.mtr.com.hk/archive/en/services/layouts/yat.pdf) toward Tiu Keng Leng on KTL | 1 | 3 | The operator layout and indoor platform label support 1. The prediction disagreed. |

Operator diagrams were used as references only. The game has no dynamic platform assignments. It is unsuitable for journey planning.

## Geometry

The route extractor joins railway ways by their endpoints, checks for a connected path with two ends, orients it to the operator sequence and carries mapped bridge, tunnel and gauge tags. It samples roughly every 6 m, with an explicit node at each stop. Coordinates are east, up and south in metres relative to HK1980 easting 835000 and northing 820000. Elevations use Hong Kong Principal Datum. A path point describes the vehicle floor. The simulated railhead is 1.082 m lower.

At each station, the compiler matches a public floor and platform boundary to the direction of the route. It puts the boarding point 1.25 m inside the screen and the train centre 1.72 m outside. At Nam Cheong, the platform 4 amenity adjoins an aisle. The compiler and station loader both select the outer parallel face. The runtime fits short screen facets to the sweep of moving coaches and cuts openings for transverse walls across the track. This leaves the original floor polygons, pedestrian paths and `metro.hk` unchanged. The fitted stop centres differ from their OSM source lines by a median 1.30 m and up to 19.12 m at Heng Fa Chuen. This measures disagreement between layers. It does not measure real-world positioning accuracy.

The horizontal fit regularises changes of direction while respecting the station tangents. The train follows chords between couplers 22 m apart. Elevation stays level under the full consist at dwell. Between stations, grades use filtered terrain on open sections and reconstruction points for underwater crossings, stacked tunnels, viaducts, junctions and the Lantau Link. The [Marine Department bridge clearance guide](https://www.mardep.gov.hk/filemanager/en/share/publications/pdf/materials/hps_bridge.pdf#page=2) provided context for the high span. It does not specify railway heights. The profiles, bore mouths, supports, terminal tails, buffer stops and turnout details are approximations. The compiler rejects a modelled grade of 4% or more. A lower numerical grade does not establish a surveyed profile.

Each physical track is drawn once where services coincide. At diverging sections the compiler projects the branch joint onto the owning track and blends the position and heading adjustment over at most 44 m. The client shares end frames at adjacent rail sections. It draws railheads, webs, feet, sleepers, decks, portal ribs, tunnel equipment and terminal buffers at distance-dependent detail. Rails use 1435 mm where the source way says so and 1432 mm otherwise. The default is a rendering assumption for ways with no applicable gauge tag. The [operator's overhead line information](https://www.mtr.com.hk/en/corporate/tenders/Q115388.html) informed the use of catenary. Mast placement, wire sag, stagger, droppers and conductor clearances are procedural. The model omits working pantographs.

The pack retains five little-endian floats per sample. They hold position, cumulative three-dimensional distance and a signed integer encoded as a float. Its magnitude describes the following interval. Bits 0 through 11 mark tube, bridge, station, open left, open right, shared geometry, canopy, tunnel mouth, station chamber, suppressed pier, 1435 mm gauge and low overhead clearance. A positive value identifies a deep tunnel for the existing camera and visibility logic. A mouth still draws lining while allowing the surrounding station to remain visible.

## Timing and reproducibility

The seed shifts service phases while keeping services sharing a single track in phase with each other. East Rail patterns stagger at Sheung Shui. Airport Express and Tung Chung share a common clock over the harbour and Lantau sections. The two Disneyland Resort trains pass on the double-track section. Single-road terminal approaches reserve time between runs. Trains appear and leave at their endpoints. Reversals, depots, signalling and the actual timetable are outside the model.

| Pattern | Interval per direction | Top speed in the model |
| --- | ---: | ---: |
| EAL, LMC, RAC | 420 s each | 26 m/s |
| TKL, TKS | 276 s each | 21.3 m/s |
| AEL | 660 s | 32 m/s |
| TCL | 330 s | 28 m/s |
| DRL | 240 s | 21.3 m/s |
| KTL | 192 s | 21.3 m/s |
| TML | 154 s | 26 m/s |
| ISL, TWL, SIL | 154 s | 21.3 m/s |

Dwell is 18 seconds. A forward and reverse speed pass limits acceleration and braking to 1.09 m/s² and reduces speed through modelled curves. The game uses a double-precision service clock and a per-run time offset. A seed change preserves the current car position. Passenger identity continues to use service, run and car index.

## Rebuild and verify

The packed client runs offline. Rebuilding requires the project Python 3.12 environment with NumPy, SciPy, NetworkX, pyproj, Shapely 2.1 or later and pyosmium, plus local source material. Keep the matching `raw/hong-kong-latest.osm.pbf`, `raw/mtr_lines_and_stations.csv`, `raw/mtr_data_complete.json`, `raw/city_ground.npy`, `raw/maps`, `data/stations.txt` and `data/metro.hk`. Use a trusted local extraction for the pickle. Run from the repository root.

```sh
.venv/bin/python tools/rail_source.py
.venv/bin/python tools/rail.py
.venv/bin/python tools/fitout.py
.venv/bin/python tools/rail.py --check-fitout
```

The last command checks all 304 board records without requiring the raw city sources. Run it whenever either pack changes. After a rail-only change, `.venv/bin/python tools/rail.py --sync-fitout data/fitout.hk` can replace the full fitout build. It regenerates the service boards, directions and guide inlays from the packed rail and metro geometry and retains the station fixtures. The result matched the full builder byte for byte on this snapshot. Use the full fitout build when the indoor survey changes.

For an isolated comparison, use the following commands.

```sh
.venv/bin/python tools/rail_source.py --output raw/check-routes.pickle
.venv/bin/python tools/rail.py --routes raw/check-routes.pickle --output raw/check-rail.hk --qa raw/check-rail.csv
cmp data/rail.hk raw/check-rail.hk
```

Each row in the audit CSV gives branch, direction, OSM relation, station code, chosen platform, first number parsed from the screen, floor elevation, OSM offset in metres, fit score, catalogue direction match and the pad's east and south coordinates. An arrival-only terminal can legitimately lack a catalogue departure in that direction. Recheck after a source update. The optional online comparison queries the operator's public prediction API slowly and writes a CSV without changing the pack.

```sh
.venv/bin/python tools/rail_source.py --audit-platforms raw/rail_qa.csv --output raw/rail_platform_check.csv
```

Use these CPU checks independently of a window system.

```sh
mkdir -p build-rail-check
for check in rail transit vehicles fitout rail_mesh
do
  g++ -std=c++17 -O2 -Isrc -Ithird_party "tests/$check.cpp" src/images.cpp -lglfw -lGLEW -lGL -lSDL2 -o "build-rail-check/$check" || exit 1
  "build-rail-check/$check" || exit 1
done
```

## Regression coverage

| Metric on the same station network | Previous build | Current build |
| --- | ---: | ---: |
| Track intervals shorter than 2 m | 207 | 0 |
| Maximum 22 m coach chord displacement | 0.945 m | 0.570 m |
| Dwell cars more than 1 cm off platform level | 247 | 0 |
| Stops with a closed wall within 1.38 m of a dwell car axis | 25 | 0 |
| Open departures missed by walking up to the shared pad | 61 | 0 |
| Overlapping periodic segment occupancy pairs | 5,848 | 0 |

The periodic test inverts the production motion curve and compares whole-consist occupancy windows modulo the common repeat interval. It checks pairs of segments within 3.47 m horizontally and 4.25 m at their midpoint heights, allowing an extra 0.5 m at each end of the train. Counts refer to overlapping sample pairs, not individual crashes. The current pack has 131,469 comparisons across 25 service pairs and a smallest simulated margin of 11.277 s. Another check verifies the relative phases for 64 seeds.

The geometry test checks 106,244 intervals including 31,966 shared intervals. It probes 74,278 actual rail meshes at 0.72 m and 1.62 m above the track's modelled car floor along three lateral positions. The 1,663,602 probes found no obstructions. All 32 shared track joins were within 2 mm in the packed game coordinates. The maximum grade was 3.794%. The smallest tail beyond a stopped train was 27 m. The 123,339 sampled approach chords remained at least 1.548 m from the tested platform wall axes and enabled backdrops. These probes are finite samples. They cannot exclude every clipping issue, particularly at outer doors, scenery boundaries and off-route camera positions.

The transit check walks all 304 exit guides, rides the 278 legs, verifies each of the 26 terminal holds and boards after each of 164 cross-line walks at 21 interchanges. It uses ten-centimetre walking steps and the actual lift and train interaction code. The fitout test separately checks visible route boards, platform screens and rendered obstructions along station walks. See [station interiors](fitout.md) for its scope.

The stop selector measures distance to the boarding side of each stationary car. This matters when opposing platform labels are offset lengthwise and on curved platforms. Of 11,260 departure door axes tested 1.25 m inside the modelled screen, 10,891 had a mapped floor. The nearest-service test picked the open train at all 10,891, compared with 1,508 wrong services when measuring only from the platform label. The remaining 369 points lacked a mapped floor at that offset. The separate `harbour_door_step` test checks the supported approaches and exercises the main doorway in both directions for every departure. A supported position does not guarantee every approach past the surrounding furniture is clear.

The `rail_mesh` test probes the final opaque station meshes along the track centreline and 1.45 m to either side. It covers 58,875 segments across all 304 stops. This catches decorative backing walls and posters that are absent from the source polygons. The station loader calls `alignRailScreens(s,data)` before indexing features. A negative `b` field on a screen tells the renderer to omit its across-track backing wall and poster while preserving the glass, threshold, ceiling, floor and route labels.

The city renderer calls `rail.carClearance(holes)` before sorting the exterior openings. This clips static exterior fill to the space occupied by the player's coach and up to two adjacent cars each way. Both exterior shaders use the same test. In the integrated test build the helper cleared terrain from the aisle at Lai King, Tai Wai and University. All 438,904 interior corners at 15,049 sampled poses fell within their clipping volumes. Terrain or solid building footprints can still intersect distant cars and appear immediately outside windows. The test does not model track excavation or exterior road clearance.

The city sorts these openings by distance together with pedestrian entrances. `Explore::onPlatform` evaluates the mapped platform side of the curved train both when selecting a service from the map and checking boarding range. The transit test requires boarding at every tested door supported by the mapped floor. Use `build/harbour_transit --all-doors` for individual error reporting.

## Capture and performance checks

These headless Linux commands build the game and repeat a platform view, an elevated crossing and one of the flyover checks. Run them from the repository root.

```sh
mkdir -p build-rail-check shots
g++ -std=c++17 -O2 -Isrc -Ithird_party src/main.cpp src/images.cpp -lglfw -lGLEW -lGL -lSDL2 -o build-rail-check/harbour
export SDL_AUDIODRIVER=dummy LP_NUM_THREADS=10
xvfb-run -a build-rail-check/harbour --mute --quality 1 --no-hud --seed 852 --size 1152 648 --station NAC --line TCL --platform 4 --dwell 5 --capture shots/rail-nac.png
xvfb-run -a build-rail-check/harbour --mute --quality 1 --no-hud --seed 852 --size 1056 594 --weather 1 --time 462.76831 --at -14600.89941 26.70232 -14258.28027 -1.37796 -0.08966 --drone --capture shots/rail-viaduct.png
xvfb-run -a build-rail-check/harbour --mute --quality 1 --no-hud --seed 852 --size 960 540 --weather 1 --station LAK --line TCL --platform 4 --ride 53.1477 --capture shots/rail-clearance.png
```

For a software rendering check, use a 960 × 540 window at Fast quality. The renderer used 556 × 313 internal pixels. This run used llvmpipe with LLVM 22.1.2 and the coach clearance hook enabled. The four 90-frame averages in command order were 67, 21, 35 and 49 fps. Nam Cheong fell below the 30 fps target. This is a sample from a shared CPU machine. Other renderers, city builds, weather and views can give different results.

```sh
export SDL_AUDIODRIVER=dummy LP_NUM_THREADS=12 HARBOUR_PROFILE=1
for flags in '--station MOK --line TWL --platform 2 --ride 44 --yaw -1.57' \
             '--station NAC --line TCL --platform 4 --dwell 5' \
             '--station MOK --line TWL --platform 2 --dwell 5' \
             '--station SUN --line TCL --platform 2 --ride 76 --yaw 1.57'
do
  xvfb-run -a build-rail-check/harbour --mute --quality 0 --no-hud --seed 852 --size 960 540 $flags --benchmark 90
done
```
