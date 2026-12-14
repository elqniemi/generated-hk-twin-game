# Station interiors

## Rendering

The offline pack `data/fitout.hk` goes with the same version of `metro.hk`, `rail.hk` and `stations.txt`. The client reads station-specific signs, finishes and fittings as part of the same stream as the platform and concourse geometry.

Both world shaders include `data/fitout.glsl`. It selects the polished aggregate, glazed mosaic, escalator grooves, linear baffles and modular ceiling panels using the existing material and emission fields. Fast mode skips the per-tile normals and specular variation.

Station entrances follow the surveyed door edges. Where a survey has both a point and a doorway for the same exit the doorway takes priority. A raised or sunken landing gets an apron or short staircase to meet the terrain. Orientation uses the floor outlines and interior approach paths. A station in a podium or mall may have no exterior door near street grade. In that case the street shortcut looks for a clear outdoor position. The platform shortcut still works.

Run `ctest --test-dir build -R '^(transit|fitout|arrivals)$' --output-on-failure` to check route geometry, exits, boarding signs, entry and street spawn positions.

## Neighbourhood boards

Each of the 98 stations has a wall-mounted, backlit district map. The game projects nearby street geometry, street names, the board location and the station's entrances into the plane of the panel. Several physical openings can share one exit code, and a single opening can carry multiple codes. The board keeps a dot for each opening and lays out each name once. The check in `tests/fitout.cpp` compares the printed names against all 594 station and exit pairs, including six at Sai Ying Pun and 14 at Central.

The board design and mounting position are generated. Use the interactive [floor plan and route preview](atlas.md) for a selectable list of entrances, levels, journeys and walking directions.

## Source data and regeneration

The included pack works offline. Rebuild it after a change to the station list, rail service order, indoor plans or walk graph. Use the existing extracted Lands Department archive and manifest in `raw/maps` with NumPy, pyproj and Shapely 2.1 or later. Run from the repository root.

```sh
.venv/bin/python tools/fitout.py
```

The converter can take `--maps PATH` and `--output PATH`. It writes one temporary file and atomically replaces its output. It does not rebuild the railway, navigation graph, texture atlases or letters.

| Pack feature | Contents in this snapshot |
| --- | --- |
| 13 | 741 lift doors, 792 turnstile openings, 232 toilet openings, 68 service units, 1,571 shop frontages, 45 bank anchors and 1,149 barrier segments |
| 14 | 304 boarding records with service ID, stop index, line, platform number, ordered station codes, boarding point, track centre and tangent |
| 15 | 41,529 nearby choices of exit and train direction, sampled along indoor paths |
| 16 | 3,762 level approach segments for the tactile guides |

The counts describe source records. Fitting a reader, ticket machine, sign or seat also requires enough usable floor and clearance from the walk. The station surfaces and public routes come from the [Lands Department indoor maps](https://data.gov.hk/en-data/dataset/hk-landsd-openmap-3d-indoor-map) and [indoor pedestrian network](https://portal.csdi.gov.hk/geoportal/?datasetId=landsd_rcd_1742809197336_78665). The boarding and direction references derive from Harbour’s rail pack. See [the map and data acknowledgements](sources.md) for Lands Department, MTR Corporation, Wheels Transit, OpenStreetMap contributors and asset credits. Keep those notices with the derived data.

## How the geometry works

* Platform signs match the track-facing wall on the boarding level against the simulated pad and train centre. The platform number disambiguates similar parallel faces. A shared departure face lists its distinct reachable termini. The next-stop display uses the very next stop on each matching departure. A strip map shows a short window of one service. An unserved face keeps its source label. Static concourse arrows follow paths computed from exits and departure pads. Travel time and service frequency remain simulated.
* Door axes repeat on the current train model’s 22 m car pitch and 4.32 m door spacing. The existing M32 pane and M33 moving cut also cover the meeting stile, jambs and warning marks. The train, carriage and door uniforms are unchanged.
* The renderer cuts sloping clearances out of intersecting walls and floor slabs, retaining interpolated texture coordinates. Where an approach doubles back directly beneath a stair, a side flight and lined opening approximate the missing return. These operations affect render meshes only. Lift openings face away from the mapped cabin centre. Gates follow turnstile opening edges. Entry and exit direction is inferred from nearby amenities and the paid-area polygon.
* `Metro::compose()` assembles meshes on the CPU. `build()` then uploads them. `Groups::select` keeps small fittings within 8 m on Fast and 28 m on higher presets. Separate flight groups use 26 m and 79 m limits. Close to a flight, its far landing can enter the view across the usual level limit. These limits use distance to the cluster bounds. No caller changes are required.
* The CPU fitout test joins every sign to the live service and checks its actual platform face, termini, next stops, glyphs and geometry. It probes opaque triangles and oriented boxes at 0.72 m and 1.62 m along each guided exit from the production spawn, skipping direct lift transfers. The transit test separately exercises the real movement and boarding code. The probes cover the nominal paths. A bobbing camera, crowds, adjacent glass and off-route viewpoints can still reveal intersections.

## Visual references and limits

The existing 54 hues retain their original values, informed by [Liang and Xiang, Journal of the International Colour Association 39, figure 6](https://www.aic-publishing.org/ojs/index.php/JAIC/article/download/299/283). The 44 additions are approximate game colours. The independent [Interfaces Institute station colour compilation](https://interfaces.institute/whole-systems/mtr-station-colour/) (CC BY 4.0, based on Chinese Wikipedia station templates) informed the hue families. These mixes have no claim to official paint specifications.

The [Mong Kok platform](https://commons.wikimedia.org/wiki/File:Mong_Kok_Station_platforms_2022_05_part1.jpg), [opposite view](https://commons.wikimedia.org/wiki/File:Mong_Kok_Station_platforms_2022_05_part2.jpg) and [concourse](https://commons.wikimedia.org/wiki/File:Mong_Kok_Station_2020_07_part15.jpg) informed the scale of the mosaics, overhead lights, fascia and directional signs. [Choi Hung](https://commons.wikimedia.org/wiki/File:Choi_Hung_Station_platforms_2021_07_part1.jpg), [Kai Tak](https://commons.wikimedia.org/wiki/File:Kai_Tak_Station_platforms_2021_06_part2.jpg) and [Exhibition Centre](https://commons.wikimedia.org/wiki/File:Exhibition_Centre_Station_platforms_2022_05_part3.jpg) informed the colour bands, warm panelling and silver finishes. No reference photograph is bundled or projected onto game geometry.

Fixtures, step subdivision, ceiling systems and placement of ads are procedural interpretations. Signage uses the game's bilingual glyphs. Escalator treads are static geometry. The compact survey sometimes compresses multiple flights into one steep segment, and the renderer can only approximate a full landing. The scene is for exploration and cannot provide real-world directions.

## Verification

The native Release tests passed with 304 supported pads, 304 walkable guided exits, 278 travel legs, zero blocked pads and zero train failures. The additional geometry check found 304 clear guides and verified centre-door hardware on every boarding record. Assembling all stations separately counted 11,921,013 triangles including instanced boxes and both detail levels. Of those, 3,683,893 belong to close detail. These are aggregate offline counts.

An isolated station build ran under Xvfb with Mesa llvmpipe, LLVM 22.1.2, 12 worker threads, seed 852, Fast, no HUD, station finish shader, a 1280 × 720 window and a 742 × 417 internal render. Each stationary sample used 105 frames at dwell 5. Mong Kok TWL platform 2 averaged 30.5 FPS, Kai Tak platform 1 averaged 35.3, Admiralty platform 1 averaged 50.5 and Tsim Sha Tsui platform 1 averaged 28.0. A separate Mong Kok walking pass averaged 35.2 FPS. Repeating Tsim Sha Tsui at 960 × 540 (556 × 313 internal) gave 35.8 FPS. The 30 FPS target is sensitive to scene complexity and CPU contention. The first Mong Kok frame submitted 36,927 triangles including the train and crowd, compared with 48,579 using the prior station renderer in the same scene.

```sh
LP_NUM_THREADS=12 HARBOUR_PROFILE=1 xvfb-run -a ./build/harbour --size 1280 720 --quality 0 --no-hud --station MOK --line TWL --platform 2 --dwell 5 --benchmark 105
xvfb-run -a ./build/harbour --size 1280 720 --quality 2 --no-hud --at 499.8 -16.33 -20.6 -.41 .08 --layer MOK --capture /tmp/fitout-escalator.png
```
