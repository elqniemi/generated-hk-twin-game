# Hong Kong hills

## Terrain and planting

Rebuild the native game when changing `src/nature.hpp`. Ship `data/nature.jpg`, `data/nature.glsl`, `data/trails.glsl`, `data/materials/`, `data/nature.hk` and the shared `data/scenery.hk`. The two world shaders bind the same atlas. Materials 34–38 cover leaves, bark, trail, granite and regional soil. The solar pass reads blue coverage for leaf shadows. No new uniforms or texture units are required.

The 5 m habitat grid follows the terrain mesh. Each 160 m tile includes a one-sample border. The game keys each grove to its map position and world seed, so tile loading order does not affect the trees. The park layer can supply measured height, crown span and trunk radius. Nearby trees use tapered rings along curved stems, forks and roots. Taller trees on downhill openings reach over the trail. The leaves grow in twisted, sometimes folded clusters with a stem anchored at the base. Ferns and broad leaves bend along separate midribs. Ridge silhouettes use fewer branches. A tiled image of overlapping crowns takes over on the ground as the understorey disappears.

The trail overlay follows the same terrain triangles and interpolated normals as the hills. At mapped junctions the middle of the dirt tread rises about 24 mm above its edges so that the two worn surfaces meet. Weathering uses continuous world coordinates. On High, steep banks use a vertical texture projection and a mix of stone, moss, soil and litter. Small plants and loose stones use the existing close-range culling groups. Larger plants and trail fixtures use 32 m groups.

The mapped contour walk at Lugard Road follows the sampled hillside. For OSM way 776756376 the live tile keeps the original bridge tag and coordinates, but clears the separate elevated walking profile once the contour path is built. This prevents a second deck above the lookout. The survey layer supplies the railings at the lookout. With `HARBOUR_NO_SURVEY` set, only the steeper sections receive procedural railings.

## Walking surfaces

The map retains 7,533 surface observations in a sorted index inside `nature.hk`. The rendering layer reads these independently of the route profile. Concrete has metre-spaced expansion joints, plates have cut seams, and ordinary pavers, flagstones, setts, asphalt and timber have their own finishes. A gravel or dirt tag sets the mix of loose stone and compacted earth. An untagged hiking track uses its existing route classification. Surveyed footpaths retain priority over inferred paving where both are present.

The two trail scans and their normal and roughness maps share the existing material arrays. Their world-space projections turn at different angles, so the gravel bed continues through a fork. The shoulder feathers into the woodland. Moss, fallen leaves, exposed aggregate and water darken the foot of the bank. Fast skips the extra normal samples and fine litter.

The tops and fronts of steps use distance from the nosing in metres. Hillside flights have worn, rounded-looking edges, grip grooves and damp margins. Sheltered urban flights keep their safety strips. Tread height comes from the same geometry used for walking. A short contact pulse follows each rise or descent independently of ordinary gait and fades with the camera sway setting.

Run `python3 tools/nature.py --finishes` to update just the surface table on a released terrain snapshot. A full rebuild also reclassifies the trails against the active terrain. Use `python3 tools/materials.py` for the scanned surfaces. `harbour_trail_grade` checks mapped finishes, mitred joints, crossfall, road preservation and physical support. `harbour_camera_motion` climbs the flight east of Sir Cecil’s Ride at both walking and jogging pace.

## Route clearance

[The shared index](../src/scenery_field.hpp) combines building outlines, paths, elevated crossings and measured street and park fixtures. Some trail segments belong to a tile kilometres from their far end. The small `scenery.hk` directory adds the missing owner references without duplicating their geometry. The runtime keeps 128 source chunks and 32 binned neighbourhoods at most. Queries work before the corresponding visible tile loads.

Surveyed tree roots stay at their supplied coordinates. [Clearance checks](../src/scenery_clearance.hpp) trim low limbs where possible and omit impossible overlaps with walking lines, vehicles, decks, fixtures and buildings. Inferred planting also clears the paved shoulder. Stones, ferns, shrubs and grass tufts shrink to fit the verge. Short grass can feather over its edge. Bench checks cover the full seat length. Aerial overhangs remain possible where the underside clears the route.

Rebuild the index after changing `paths.hk`, `streets.hk`, `nature.hk` or `blocks.hk`. The generator reads the shipped packs using the Python standard library. The default check exercises a sample and an unusually long hiking route. The optional scan checks all street and park tree candidates.

```sh
python3 tools/scenery.py
cmake --build build --target harbour_scenery_clearance
build/harbour_scenery_clearance --all
```

## Travel menu and native captures

Use the outdoor ground layer, `db.floorPoint({x,0,z})`, and angles in radians. These positions are for the game. Keep Y dynamic across DTM revisions. These positions are sampled by the movement tests.

| Place | X | Z | Yaw | Pitch | Weather |
|---|---:|---:|---:|---:|---:|
| Braemar Hill, Red Incense Burner Summit | 3334.8 | 4063.8 | -1.325 | -.145 | 4 |
| Lo Fung Au, summit trail junction | 3395.35 | 4151.81 | -.05 | .05 | 1 |
| Victoria Peak, Lugard Road Lookout | -1833.7 | 4522.88 | .85 | -.135 | 1 |
| Lugard Road approach above Central | -1826.3 | 4538.4 | -.15 | -.10 | 1 |
| Sir Cecil's Ride stairs | 4287.3 | 4156.7 | .72 | .021 | 1 |
| Summit trail, uphill | 3383.2 | 4115.8 | -.54 | .119 | 1 |
| Summit loop, harbour view | 3335.9 | 4064.7 | -1.12 | -.13 | 1 |
| Summit OSM point looking at trig 144 | 3340.88 | 4069.72 | -.92 | -.061 | 1 |
| Lugard Road entrance by Mount Austin Road | -1553.7 | 5282.9 | -.81 | .114 | 1 |
| Lions Pavilion moon gate | -1425 | 5328 | .21 | -.006 | 1 |
| Lions Pavilion overlooking Central | -1422 | 5317.62 | .49 | -.17 | 1 |
| Peak Tower forecourt, FOV 84° | -1526 | 5323 | .54 | .49 | 1 |

The Peak circuit and tower are separate from the summit trig station. [Lo Fung Au](https://www.openstreetmap.org/node/5588327819) connects via OSM 895736951, 123533051, 105734898 and 123533052 to the loop around [Red Incense Burner Summit](https://www.openstreetmap.org/node/1377259599). The beacon uses the [Lands Department station 144](https://www.geodetic.gov.hk/SummarySheet/144.pdf) position E 838337.851, N 815933.972 and local terrain elevation. The [Lugard lookout](https://www.openstreetmap.org/node/4140175192) is beside [viaduct 776756376](https://www.openstreetmap.org/way/776756376). The entry is on [Lugard Road 300497950](https://www.openstreetmap.org/way/300497950).

Run from the repository root with the integrated native binary. High stills use four jittered samples. Set `SAMPLES=1` for a faster framing check.

```sh
GAME=${GAME:-./build/harbour}
mkdir -p shots
capture_hill() {
  file=$1
  weather=$2
  shift 2
  xvfb-run -a "$GAME" --seed 852 --time 42 --quality 2 --samples "${SAMPLES:-4}" --size 1920 1080 --mute --no-hud \
    --weather "$weather" --capture "shots/nature-$file.png" --ground "$@"
}
capture_hill braemar 4 3334.8 4063.8 -1.325 -.145
capture_hill lo-fung-au 1 3395.35 4151.81 -.05 .05
capture_hill summit-trail 1 3383.2 4115.8 -.54 .119
capture_hill cecil 1 4287.3 4156.7 .72 .021
capture_hill under-canopy 1 4284.4 4163.3 .45 .85
capture_hill bank 1 4284.4 4163.3 -.38 -.45
capture_hill beacon 1 3340.88 4069.72 -.92 -.061
capture_hill summit 1 3335.9 4064.7 -1.12 -.13
capture_hill entry 1 -1553.7 5282.9 -.81 .114
capture_hill lugard 1 -1833.7 4522.88 .85 -.135
capture_hill viaduct 1 -1826.3 4538.4 -.15 -.10
capture_hill dusk 4 -1826.3 4538.4 -.15 -.10
capture_hill pavilion 1 -1425 5328 .21 -.006
capture_hill peak 1 -1526 5323 .54 .49 --fov 84
```

## Build, tests and performance

Run the Python steps only when rebuilding the assets. The map builder uses the shared Geofabrik Hong Kong extract, roads, parks and buildings pickles, and the same terrain used by `geo.py`. Regenerate `nature.hk` after changing the source terrain. The atlas can be rebuilt separately. It requires only Pillow, NumPy and the four diffuse maps listed below.

```sh
PYTHONPATH=tools .venv/bin/python tools/nature.py
PYTHONPATH=tools .venv/bin/python tools/nature_atlas.py
g++ -std=c++17 -O1 -Ithird_party -Isrc -o raw/nature-qa tests/nature.cpp src/images.cpp -lglfw -lGLEW -lGL -lSDL2
raw/nature-qa
for q in 0 1
do
  SDL_AUDIODRIVER=dummy LP_NUM_THREADS=4 xvfb-run -a "$GAME" --seed 852 --place cecil --no-hud --mute \
    --weather 1 --time 42 --benchmark 60 --quality "$q" --size 960 540
done
SDL_AUDIODRIVER=dummy LP_NUM_THREADS=4 xvfb-run -a "$GAME" --seed 852 --place cecil --no-hud --mute \
  --weather 1 --time 42 --benchmark-walk 120 --quality 0 --size 960 540
```

The CPU test decodes every chunk, verifies indices and finite positions, and checks repeatability across different build orders and seeds. It checks all atlas cells, 64 tree profiles at four detail levels, terrain normals on both sides of the map origin, and the graded fork at Lo Fung Au. With the current street profiles loaded, the Walker test covers 22 spawns, the 123.27 m summit approach and 3,482.27 m of connected Lugard and Harlech roads in one walk. It also checks the walking elevation on 302.69 m of viaduct. The last two endpoints of the circuit are about 8 m apart at the two road entrances.

The current pack contains 9,900 classified ways, 4,711 stair sections and 287 numbered distance posts. This includes the [Shek O coastal stair and village footways](grade.md). The importer skips one incomplete multipolygon in this extract.

The native tests ran on a shared llvmpipe host with four worker threads. At Sir Cecil’s Ride, High submitted 194,533 triangles and 191 draws. The prior build submitted 204,552 triangles and 180 draws. The extra groups allow small verge plants to drop out at short range.

In paired 60-frame stationary checks at 960 × 540 output, Low averaged 36.2 fps and the previous build averaged 32.4 fps. Medium averaged 6.5 fps and 6.9 fps respectively. Reversing the run order put both Medium builds at 7.3 fps. Timings fluctuate under concurrent rendering.

The following walking checks use `--place cecil --seed 852 --time 42 --weather 1` with the HUD hidden. The 120-frame runs produced identical final PNGs. Repeating the four-sample High still at 1920 × 1080 also gave identical PNGs. A separate single-sample check with a different seed changed the vegetation.

| Preset | Output | Scene resolution | Frames | Average fps | p95 frame time |
|---|---|---|---:|---:|---:|
| Low | 960 × 540 | 556 × 313 | 120, twice | 42.0 and 41.9 | 36.0 and 30.3 ms |
| Low | 1920 × 1080 | 1113 × 626 | 90 | 17.2 | 83.5 ms |
| Low with `--scale .25` | 1920 × 1080 | 480 × 270 | 90 | 31.2 | 43.2 ms |
| High | 1920 × 1080 | 1920 × 1080 | 18 | 1.54 | 825.6 ms |

These software-rendered samples do not establish sustained 30 fps at full resolution. The low internal resolutions visibly soften leaf edges. The High stills retain the full canopy and surface detail.

## Sources and scope

The map tool uses NumPy, pyproj, Shapely 2.1, rasterio, osmium and Pillow. It caches the source observations in `raw/nature-observations.pickle`. The atlas generator downloads four [Poly Haven CC0](https://polyhaven.com/license) 1K diffuse maps on the first run and verifies their MD5 checksums against `tools/nature_atlas.py`.

| Source | Creator | In-game use |
|---|---|---|
| [Japanese Camphor Bark](https://polyhaven.com/a/japanese_camphor_bark) | Charlotte Baglioni | Bark and timber |
| [Rocky Trail](https://polyhaven.com/a/rocky_trail) | Amal Kumar | Broken stone on hiking paths |
| [Rocky Trail 02](https://polyhaven.com/a/rocky_trail_02) | Amal Kumar | Compacted earth and small gravel |
| [Gravel Concrete 04](https://polyhaven.com/a/gravel_concrete_04) | Dimitrios Savva | Treads, risers and concrete |
| [Grey Stone Path](https://polyhaven.com/a/grey_stone_path) | Amal Kumar | Irregular stone |
| [Cobblestone Floor 05](https://polyhaven.com/a/cobblestone_floor_05) | Rob Tuytel | Setts and cobbled sections |
| [Mossy Rock](https://polyhaven.com/a/mossy_rock) | Rob Tuytel | Granite, lichen and moss |
| [Stony Dirt Path](https://polyhaven.com/a/stony_dirt_path) | eye-candy.xyz | Soil with generated twigs and leaf litter |

The 2048 × 2048 RGB atlas contains sixteen 512 px cells. Eleven original, seeded plant drawings store premultiplied red and green reflectance with blue coverage. Cell 7 stores a full-colour overhead crown texture. The bottom row holds the four wrapped ground and bark maps. The five repeating textures have a 16 px border. Rebuilding with the same cached maps and Python environment produced identical JPEG bytes.

© [OpenStreetMap contributors](https://www.openstreetmap.org/copyright), ODbL. Nature data uses land-cover polygons, way surfaces and furniture from the shared 2026-12-12 extract. Preserve the project's Hong Kong Lands Department attribution for terrain, buildings and the 3D-BIT00 landmark.

Unsurveyed tree positions within mapped cover, species, ground scatter, stair treads, roadside railings and sign designs are procedural. The trailhead direction boards illustrate mapped routes. Mapped distance posts retain their actual references. Hillside stair collision follows the individual tread tops. Vegetation and small surface litter remain decorative. The [Lions Pavilion](https://thingstodoinhk.com/article/the-lions-pavilion) is an approximation of LandsD block 1103118632. The tower uses the existing surveyed skyline asset, which stops at 397 m, plus a generated foundation. No new transport service or navigation graph is introduced.
