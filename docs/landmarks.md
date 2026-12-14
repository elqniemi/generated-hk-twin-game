# Victoria Harbour and the distant city

The landmark pack contains 142 georeferenced photographic building parts from 22 Hong Kong map sheets. Some sites consist of several parts. For example, the Arch includes a high bridge, and the two Lippo Centre towers sit on a separate podium. The [runtime table](../data/landmarks.txt) lists the original BuildingID, stable layer number, display name, 3DS member, sheet and bounding box in metres. The [source catalogue](../tools/landmarks_catalog.py) also records each JPEG and mesh CRC32. Layer numbers have intentional gaps.

The camera can see the same sites from both sides of Victoria Harbour and from the Peak. Coverage includes the Central piers and IFC, the Tamar arch and Admiralty, Wan Chai's convention centre and Central Plaza, the Tsim Sha Tsui waterfront, the Kowloon Station cluster, Sheung Wan, Mid-Levels, the Peak Tower and selected outlying towers. A separate set of 24,572 simplified building outlines fills in the more distant districts.

## Data sources and terms

**© Lands Department, Government of the Hong Kong Special Administrative Region.** The Government, the Lands Department and the relevant organisations own the intellectual property rights in the supplied data and all copies. The Government provides these data through [DATA.GOV.HK](https://data.gov.hk/) and the [Common Spatial Data Infrastructure Portal](https://portal.csdi.gov.hk/).

* [3D Spatial Data 3D-BIT00](https://data.gov.hk/en-data/dataset/hk-landsd-openmap-development-hkms-digital-3d-bit00/resource/678ff128-5a85-4268-9f4f-986c174894d1) supplies the geometry and photographs. The [CSDI dataset](https://portal.csdi.gov.hk/geoportal/?datasetId=landsd_rcd_1637306559892_42396&lang=en) publishes a [sheet index](https://portal.csdi.gov.hk/server/rest/services/common/landsd_rcd_1637306559892_42396/FeatureServer/0). Look up `SHEETNO` and use `Format_3DS` for the current archive URL. The JPEG member has the same stem as the 3DS member. A few parts share identical imagery.
* [Building](https://data.gov.hk/en-data/dataset/hk-landsd-openmap-landsd-building/resource/e62b1e3f-c766-408f-a104-7848a775cbba) provides building outlines and levels through the project's aligned [blocks](../data/blocks.hk). The local source is the 19 November 2026 Building Outline release. The [5 m digital terrain model](https://www.landsd.gov.hk/landsd_psi_data/SMO/data/Whole_HK_DTM_5m.zip) contributes to the terrain grid. See the [world data credits](sources.md) for the other inputs to blocks and terrain.

The [DATA.GOV.HK terms](https://data.gov.hk/en/terms-and-conditions) and [CSDI terms](https://portal.csdi.gov.hk/csdi-webpage/doc/TNC) permit free commercial and non-commercial reproduction and distribution subject to their conditions. These include source attribution, acknowledgement of ownership and indemnity obligations. Keep these credits with redistributed copies. The providers supply the data as available, without warranty. This project has converted, simplified and supplemented the data independently. The providers do not endorse it.

**© [OpenStreetMap contributors](https://www.openstreetmap.org/copyright)**, [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/), from the [Geofabrik Hong Kong extract](https://download.geofabrik.de/asia/china/hong-kong.html) dated 12 December 2026. The OSM-derived database components are available under the ODbL. The wheel follows [way 323202868](https://www.openstreetmap.org/way/323202868). The planted bed on Findlay Path follows [way 829557876](https://www.openstreetmap.org/way/829557876). The Clock Tower pools follow [way 184574179](https://www.openstreetmap.org/way/184574179) and [way 184574177](https://www.openstreetmap.org/way/184574177). The Tsim Sha Tsui quay follows part of [way 1118061040](https://www.openstreetmap.org/way/1118061040). The Central and Wan Chai shorelines use [276452994](https://www.openstreetmap.org/way/276452994), [1114868225](https://www.openstreetmap.org/way/1114868225) and [1118341924](https://www.openstreetmap.org/way/1118341924).

## What is reconstructed

The seven entries under `SITES` in the catalogue use registered outlines and levels. Their architecture is generated. They cover the towers and bases of [M+](https://www.mplus.org.hk/en/the-building/design/) and the [Hong Kong Palace Museum](https://www.hkpm.org.hk/en/about/the-building), [The Henderson](https://www.hld.com/en/properties-in-hong-kong/properties-for-lease/the-henderson), [Cheung Kong Center II](https://www.ckc2.com/en/exquisite-architecture.html) and the planted bed beside the Peak Galleria. That last footprint used to produce an elevated concrete slab across the path. The [M+ facade](https://www.mplus.org.hk/en/mplus-facade/) carries an original seeded wave pattern.

* The [Hong Kong Observation Wheel](https://www.gohk.gov.hk/en/spots/spot_detail.php?spot=Hong+Kong+Observation+Wheel) is a 60 m wheel with 42 gondolas. The [project description, page 9](https://www.districtcouncils.gov.hk/central/doc/2012_2015/en/working_groups_doc/harbourfront/969/20140514-WGCWDH-Paper-5-2014.pdf#page=9) also identifies a VIP cabin. The supports, hub, glazing and rotation rate are visual approximations. The cabins stay upright as the wheel turns.
* The [Central Plaza spire and Lightime clock](https://www.gohk.gov.hk/en/spots/spot_detail.php?spot=Central+Plaza+Lightime%3Csup%3ETM%3C%2Fsup%3E) use the documented 374 m height above grade and four quarter-hour bands. The Clock Tower's four face centres come from the texture coordinates of its surveyed walls. At walking distance the new hands and Lightime share a simulated clock starting at ten past ten. Colours, illumination and other tower light shows are illustrative. They have no live connection to the displays.
* At Central Station exit J3 the [Court arcade and Club façade](../src/skyline_central.hpp) follow the edges and vertical datums of survey layers 69 and 147. Close views resolve the Court's arches, columns, cornice and parapets in geometry. The Club's masonry wraps around the curved lower wall with its windows cut at the matching photograph coordinates. Joint spacing, recesses, colours, mouldings and interior light are estimates from the shipped photographs. The landmarks keep the original outer collision boundaries. Beyond walking distance both fall back to their surveyed photo meshes.
* The [Cultural Centre](https://www.hkculturalcentre.gov.hk/en/hkcc/aboutus/reports/2018_20_Biennial%20Report_Eng.pdf#page=4) retains its surveyed saddle roof. Its sparsely textured exterior gets tiled walls fitted to measured eaves, triangular piers and a recessed lobby. The pool rims, palms and sloping stone quay supplement the mapped ground. Twelve pier parts have supports that extend beneath the waterline. These additions are scenery. Walking surfaces and collision come from the existing city systems.
* [Central Pier 7](https://fpf.ccidahk.gov.hk/en/location/detail.php?id=147) and the [Maritime Museum at Pier 8](https://www.discoverhongkong.com/eng/place-to-go/culture/hong-kong-maritime-museum.html) inform the ferry frontage. Some source atlases leave grey patches at the ends of the piers. The arcade, gables, balustrades, fenders and signage are original geometry fitted to the survey edges.

The Expo Promenade uses [way 184761786](https://www.openstreetmap.org/way/184761786) and [node 1952740876](https://www.openstreetmap.org/node/1952740876) to place two approximate reconstructions. The [Tourism Board](https://www.discoverhongkong.com/eng/place-to-go/travel.guide-golden-bauhinia-square.html) describes the six-metre golden flower on its red granite base. The [government description](https://www.info.gov.hk/info/monument/eng.htm) supplies the dimensions, granite treatment and commemorative rings of the 20 m monument. Flagstaff positions come from the same OSM extract, nodes 1952740917–18 and 9221220210–12.

The reference pages above inform the design. No photographs, artworks or logos from those pages are bundled. Some survey photographs show earlier finishes, lighting, tenants or surroundings. Distant texture projections can flatten recesses and narrow crowns. Some podium joints and lower courses are inferred, especially where survey vintages differ.

## Build and verification

Runtime needs only the shipped packs and JPEGs. Rebuild them from the repository root with the existing `data/blocks.hk` and project terrain cache. The shared geographic reader accepts `raw/city_ground.npy`, `raw/terrain.npy` or the unpacked `raw/Whole_HK_DTM_5m.asc` with Rasterio. The conversion uses Python 3.12, NumPy, Pillow, SciPy, Shapely, pyproj, curl and the [meshoptimizer](https://github.com/zeux/meshoptimizer) shared library. The tested Linux library is `libmeshoptimizer.so` from `libmeshoptimizer-dev` 0.22, an offline tool under the [MIT licence](https://github.com/zeux/meshoptimizer/blob/master/LICENSE.md).

```sh
.venv/bin/python tools/landmarks.py build --output raw/landmark4-rebuild
.venv/bin/python tools/skyline.py --output raw/landmark4-rebuild
diff -qr data/landmarks raw/landmark4-rebuild/landmarks
for name in landmarks.txt landmarks.hk skyline.hk
do
  cmp "data/$name" "raw/landmark4-rebuild/$name"
done
```

The builder reuses local members in `raw/bit/3DS` and `raw/landmark4-cache/3DS`. It reads only the needed ZIP ranges on a cache miss, throttles requests and checks the catalogue's CRC32 values. Use `build --offline` for a fully cached rebuild. Changed members require a fresh correspondence check. The tested cached rebuild produced identical bytes with NumPy 2.5.5, Pillow 13.0.0, SciPy 1.18.1 and Shapely 2.2.0. JPEG encoders and geometry libraries can differ between machines. Omit both `--output` options to regenerate in `data` after verification.

The importer converts HK1980 Grid eastings and northings to local east, up and south coordinates with origin (835000, 820000). It preserves source heights. Near meshes retain the photograph's UV seams. For complex distant meshes the builder welds positions, simplifies with a metric error limit, then projects four elevations and a roof with depth testing and padded texture borders. Several prominent crowns retain their original seams at both distances. The skyline builder excludes all substituted BuildingIDs, carries storey counts and records the 160 m parent tile of each outline within a 480 m cell. The unused Y of a skyline point stores the change in source edge index minus one. Unchanged runs therefore cost zeros before compression. Each merged segment follows the edge with the largest projected contribution, and every retained edge keeps its street address for window spacing and light circuits.

The 142 pairs of JPEGs use 14,507,665 bytes near and 2,250,392 bytes far. With the lookup table and two binary packs the total is **21,831,437 bytes**. Preserving source edges costs 103,172 compressed bytes and adds no vertices to the GPU mesh. At runtime the renderer reads photographic geometry on demand, defers texture creation until a model is visible and discards high-resolution skins beyond the near neighbourhood. Shadow-only loads need no JPEG. The Fast renderer can draw nearby landmarks separately from the cached depth panorama. The two passes use the same snapped 80 m anchor to decide which parts to draw. The usual single-pass entry point remains available.

Run the standalone test from the project root. It needs no graphics context.

```sh
mkdir -p raw/landmark4-check
g++ -O2 -std=c++17 -Isrc -Ithird_party tests/skyline.cpp src/images.cpp \
  -lglfw -lGLEW -lGL -lSDL2 -o raw/landmark4-check/skyline
raw/landmark4-check/skyline
```

With a desktop OpenGL 3.3 context, `xvfb-run -a raw/landmark4-check/skyline --gl 60` also tests the renderer. It checks the Fast background cache, revisits a High camera after moving to the opposite shore and checks that remote model resources are released. The optional frame count measures the skyline component in isolation. It excludes the rest of the city and simulation.

For the Central street detail use `--station CEN --street --quality 3` or `--ground -391 4197 -1.87 .146 --fov 54`. Try `--weather 5` for wet streets at night. A close photo wall elsewhere gets extra material detail on High and Ultra. The renderer measures the projected pixel footprint and restores local contrast and small-scale relief only while the photograph is magnified.

For visual checks use `--place harbour --fov 47`, `--at -483 11 3320 .07 .116 --fov 45`, `--at 574 6.05 2867 -.844 .138 --fov 53`, `--ground -1515 5328 .25 .38 --fov 67`, `--at -303 7.12 3429 -2.75 .077 --fov 43` or `--at 948 7.24 3858 -.104 .122 --fov 48`. Use `--weather 1` for daylight and `--weather 2` for night. Keep the seed, scene time and camera fixed when comparing changes.

## Renderer integration

`Skyline::init()`, `has(BuildingID)`, `draw(r)` and the shadow collector's `Landmark::load(models, lod)` are backward compatible with existing callers. The unit test needs the same include paths and image library as the game.

The Fast cache path in [city.hpp](../src/city.hpp) draws nearby parts on every frame. Both passes use the same horizon origin that invalidates the depth panorama. This allows caching even within 113 m of a landmark. Uncached frames still use `skyline.draw(r)`.

```cpp
skyline.drawNear(r,origin);
distant.draw(r,origin,[&]{skyline.drawFar(r,origin);r.draw(far);});
r.skyPending=false;
r.environment(false,lights);
```

Material 45 receives horizontal bay counts in U and storeys in V. Material 44 uses negative vertex `E` to identify a floodlit non-office surface. The High and Fast shaders suppress occupied windows there and give the Clock Tower, piers and museum shells a warm wash at night.


## Lighting after dark

The High and Balanced shaders group office lights on circuits across adjacent bays. Flats get shorter groups and a warmer bias. At smaller projected sizes the shader blends individual panes into clusters of lit suites, then into a stable average once even those clusters are smaller than a pixel. The seed fixes which suites are lit. Floor count and surveyed height identify plausible pitches for 83 of 142 model parts. The other parts use estimated spacing or floodlighting. Colours, power, sills, parapets, use patterns and operating hours are visual estimates.

Run `python tools/lighting.py` after the street and building compilers. It writes the model registrations in `data/storeys.txt` and three overlapping illumination maps in `data/lamps.jpg` using 144,995 [Highways Department lamp locations](https://data.gov.hk/en-data/dataset/hk-hyd-plis-lamppostdata). These estimates are separate from the nearby 3D poles and lights. At 32, 6 and 2 metres per texel the maps cover the territory, urban core and harbour respectively. The renderer waits until the first exterior dusk or night view to allocate their full texture. Distant points of light use the [fitted lamp index](streets.md#street-lamps). Their positions and colour follow the visible lenses. They fade out as the fixtures come into view. Lamp sites at apparent water level are suppressed to avoid isolated lights over the water. Their positions on elevated routes may be approximate. The [lighting test](../tests/night.cpp) checks the source counts and registration against the street pack.

For a repeatable comparison use `./play --at -194 56 3685 -2.158 .085 --drone --no-hud --weather 2 --fov 57 --quality 2` and change the weather with V.
