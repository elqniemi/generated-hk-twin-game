# Hong Kong hills

## Integration

The headers use the existing mesh builder, terrain samples, camera culling and shadow pass. There is one extra RGB sampler and no new runtime library. Ship `data/nature.hk`, `data/nature.jpg` and `data/nature.glsl` together, about 6.06 MB total.

1. In `terrain.hpp`, replace the old tree definition after `Surface` with `#include "nature.hpp"`. The public signature stays `void tree(Mesh&,vec3,u32,float,bool)`.
2. In `Tile::init`, immediately after loading the buildings, use `buildings.erase(std::remove_if(buildings.begin(), buildings.end(), natureOpenBay), buildings.end());`. This replaces the solid Lions Pavilion placeholder with open bays. Keep Peak Tower in the skyline pack.
3. In the street loop, use `if(f.k==2 && !natureRoad(g,fixtures,f,lod)) Surface::road(g,f,lod-1);`. Pass the original tile LOD to natureRoad. This draws mountain paths on the terrain, including Lugard Road's contour viaducts.
4. **Guard the entire park branch** with `if(f.k==5 && !naturePark(f))`. The branch otherwise covers some of the forest floor with another lawn and plants a row of trees on the polygon boundary. Urban parks are retained.
5. Call `natureTile(g,fixtures,k,lod);` on the ground mesh after props, before baking the groups, at all LODs. This shades existing terrain vertices and adds regional cover, steps, signs, the pavilion and the foundation below the surveyed tower.
6. In renderer initialization, use `loadTexture(9,"nature.jpg");` and in `configureMaterial` use `world.set("natureAtlas",9);`. The solar pass should sample the same unit and discard material 34 when the blue channel is below .35. In `Shader::init` append `if(file=="world.frag"||file=="lite.frag") source+=slurp("data/nature.glsl");` after common.glsl and before the fragment source.

Use the following branch before the surfaces branch in `world.frag`.

```glsl
 }else if(M>=34 && M<=38){
  natureMaterial(M,uv,P,N,dist,n,albedo,rough);
 }else if(M<16||M==31){
```

In `lite.frag` replace the two separate branches for 34 and 35–38 with this one. The blue-to-green ratio on materials 36 and 38 encodes exposed rock while preserving a neutral fallback tint. The helper decodes it and blends the trail edge into the surrounding vegetation.

```glsl
 }else if(M>=34 && M<=38){
  natureLite(M,uv,P,N,dist,n,a);
 }else if(M<16||M==31||M==49){
```

## Travel menu and native captures

Use the outdoor ground layer, `db.floorPoint({x,0,z})`, and angles in radians. These positions are for the game. Keep Y dynamic across DTM revisions. The first four rows are suggested menu entries. All the listed positions passed movement tests on the 17:52 UTC terrain build.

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

Run from the repository root. Set `GAME=raw/nature` to reproduce the isolated test build on this machine, or use the integrated native binary.

```sh
GAME=${GAME:-./build/harbour}
mkdir -p shots
capture_hill() {
  file=$1
  weather=$2
  shift 2
  xvfb-run -a "$GAME" --seed 852 --time 42 --quality 2 --size 1440 900 --mute --no-hud \
    --weather "$weather" --capture "shots/nature-$file.png" --ground "$@"
}
capture_hill braemar 4 3334.8 4063.8 -1.325 -.145
capture_hill lo-fung-au 1 3395.35 4151.81 -.05 .05
capture_hill summit-trail 1 3383.2 4115.8 -.54 .119
capture_hill cecil 1 4287.3 4156.7 .72 .021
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

Run the Python steps only when rebuilding the assets. The inputs are the shared Geofabrik Hong Kong extract, roads, parks and buildings pickles, and the same terrain used by geo.py. Regenerate nature.hk after changing the source terrain. Neither tool rewrites any of those inputs.

```sh
PYTHONPATH=tools .venv/bin/python tools/nature.py
PYTHONPATH=tools .venv/bin/python tools/nature_atlas.py
g++ -std=c++17 -O1 -Ithird_party -Isrc -o raw/nature-qa tests/nature.cpp src/images.cpp -lglfw -lGLEW -lGL -lSDL2
raw/nature-qa
for q in 0 1
do
  HARBOUR_PROFILE=1 xvfb-run -a "$GAME" --ground 4284.4 4163.3 .45 .02 --no-hud --mute \
    --weather 1 --time 42 --benchmark 60 --quality "$q" --size 960 540
done
```

The CPU test decodes every chunk, verifies indices and finite positions, tests repeatability across different build orders and seeds, and exercises the real Walker on the ground. It checked 22 spawns, the 123.27 m summit approach and 3,482.27 m of connected Lugard and Harlech roads in one walk, including the 302.69 m viaduct. The last two endpoints of the circuit are about 8 m apart at the two road entrances.

The 17:52 terrain revision yielded 9,898 classified ways, 4,710 stair sections, 385 survey pillars, 266 rocks, 287 numbered distance posts and 295 signs. The importer skips one incomplete multipolygon in this extract. The 5 m cover grid is stored by tile with a one-sample border. Distant tiles keep sparse crown silhouettes. Near cover uses 32 m groups, and the densest branches and roots are concentrated beside paths.

The twelve native 1440 × 900 screenshots used the isolated integration above, with GL error 0. Headless llvmpipe is software rendering. At Sir Cecil's Ride with 960 × 540 output and 60 samples, quality 0 averaged 30.3 fps at 556 × 313 internal resolution, 55,407 triangles and 40 draws. Quality 1 averaged 12.0 fps at 806 × 453, 142,245 triangles and 88 draws. Quality 0 had a 48.7 ms p95 frame time. These measurements do not establish a sustained 30 fps target on other scenes or WebGL.

## Sources and scope

The Python tools require numpy, pyproj, shapely 2.1, rasterio, osmium and Pillow. The map builder caches source observations in `raw/nature-observations.pickle`. The atlas generator downloads four [Poly Haven CC0](https://polyhaven.com/license) diffuse maps on the first run, checks their hashes and wraps them into one 2048 × 2048 RGB texture. These are [Japanese camphor bark](https://polyhaven.com/a/japanese_camphor_bark), [Rocky trail](https://polyhaven.com/a/rocky_trail), [Mossy rock](https://polyhaven.com/a/mossy_rock) and [Stony dirt path](https://polyhaven.com/a/stony_dirt_path). All foliage cells are original seeded drawings. No reference photos are distributed.

© [OpenStreetMap contributors](https://www.openstreetmap.org/copyright), ODbL. Nature data uses land-cover polygons, way surfaces and furniture from the shared 2026-12-12 extract. Preserve the project's Hong Kong Lands Department attribution for terrain, buildings and the 3D-BIT00 landmark.

Tree positions within mapped cover, species, ground scatter, stair treads, roadside railings and sign designs are procedural. The trailhead direction boards illustrate mapped routes. Mapped distance posts retain their actual references. Steps visually follow the walking surface. Terrain and existing street collision govern travel, so props do not obstruct movement. The [Lions Pavilion](https://thingstodoinhk.com/article/the-lions-pavilion) is an approximation of LandsD block 1103118632. The tower uses the existing surveyed skyline asset, which stops at 397 m, plus a generated foundation. No new transport service or navigation graph is introduced.
