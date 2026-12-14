# Driving beneath Victoria Harbour

Each harbour crossing connects ordinary streets through two one-way tubes. After discovering the [McLaren at Café Macchina](driving.md), open the city map with **Tab**, choose **Drives** and select a crossing. **Reverse trip** changes shores. **Start drive** puts the car on the open approach with guidance to the opposite shore. You can also reach the entrance from the surrounding streets.

Enter under the green arrows. Steering, reversing, braking and all three camera views stay available. **R** realigns the car with traffic in the same tube. Parking resumes beyond the retaining walls where there is room to stand on a street.

| Crossing | Northbound destination | Southbound destination | Lanes each way | Covered length per bore |
| --- | --- | --- | --- | --- |
| Cross-Harbour Tunnel | Hung Hom | Wan Chai | 2 | 1.85 km |
| Western Harbour Crossing | West Kowloon | Hong Kong Island | 3 | 1.96–1.98 km |
| Eastern Harbour Crossing | Lam Tin | Quarry Bay | 2 | 2.27–2.28 km |

The portal locations, bends and directions come from the local OpenStreetMap road extract. Lengths in the table are horizontal centreline distances in the game. The game models the vertical curves, widths, lighting, ventilation and finishes without an engineering survey. The northbound Western cut widens at the mapped Kowloon slip road and both exit lanes join the street. The open approaches continue along the mapped road past low spots in the terrain to meet a dry road on both shores. Other OSM tunnels remain excluded. These motorway crossings have no pedestrian route or underground traffic timetable.

## One profile for driving and guidance

[The generator](../tools/road_tunnels.py) contains the directed OSM way lists, including ranges on the approach ways. It checks that consecutive ways meet at the same endpoint, keeps every mapped node, samples the ground at the joins and generates intermediate sections on long edges. The road descends to an immersed section with a rounded change of grade. The [generated coordinates](../src/road_tunnel_data.hpp) are compiled into native and WebAssembly builds. There is no network lookup or extra asset load.

[The path model](../src/road_tunnel_path.hpp) measures distance along each bore from the first open section. `road_tunnels::locate(p)` returns a horizontal projection. Check `level(p)` before using its height, since the same coordinates may also be at the harbour surface. `depth()` is the horizontal distance to the closer portal and becomes negative outside. The side walls, tyre contacts, suspension and lane paint share the same mitered cross sections. The last 14 metres at either end blend back to the local camber.

[The motor graph builder](../tools/routes.py) uses the same profiles, preserves one-way arcs and sets bit 128 for the modelled grades. The route consumer retains those heights when projecting guidance onto roads. The walking graph is independent.

## Drawing and sound

[The scene](../src/road_tunnels.hpp) belongs to City. `drawEnclosed` runs before the normal city pass. It can submit just the tunnel when the exterior is out of sight. When facing daylight, the city projection clips the fill at the visible exit. `openings` adds short oriented volumes to the existing terrain cuts. `draw` restores the main projection and draws the road and lining. The city still draws before the car. Cockpit mirrors reuse resident geometry.

[The mesh builder](../src/road_tunnel_mesh.hpp) follows the profile with a slab, kerbs, tiled walls, bevelled ceiling, service ducts, emergency cabinets, ventilation fans and bilingual signs. Lamps and fittings are spaced by distance along the entire bore. Short sections are cached around the lens and released as it moves away. The weather transition reduces wet grip loss under cover and fades in two stereo engine reflections on the existing audio callback.

## Rebuilding and checks

To start the northbound Cross-Harbour drive in the native game, run `harbour --place macchina --enter --drive-route cross-n`. The other route IDs are `cross-s`, `west-n`, `west-s`, `east-n` and `east-s`. The suffix names the direction of travel.

With the original local road extract and ground raster available, run `.venv/bin/python tools/road_tunnels.py` from the repository root to regenerate the C++ data. The ordinary routes build then uses those same survey inputs. Regenerate the motor graph together with any alignment change.

The [native regression](../tests/road_tunnels.cpp) starts eight metres before each approach, drives all 14 through lanes and both Kowloon exit lanes with steering and throttle and continues past each far join. It also checks the road grade, water separation, guard walls, camera orbit, reversal, recovery and audio block boundaries. Run `harbour_road_tunnels --routes` from the repository root with the matching routing pack to check the six directed plans against the driving surface.
