# Public indoor surveys

The game reads `data/indoor.hk` through the existing indoor reader. The accompanying [snapshot](../data/indoor.sources.json) identifies the local archives and records SHA-256 checksums for the inputs and output. It is for reproducibility and is not required by the game. The import leaves the 280,434 streamed parts in `blocks.hk` untouched. Each survey is attached by tile, part ID and first footprint coordinate.

The shipped snapshot processes all 689 non-station archives. It attaches observations for 652 venues, including 62 of 63 shopping centres. Of these venues, 568 have usable room outlines. The importer adds 22,649 rooms, including 10,527 shop bays, and associates 17,892 rooms with measured doors. Combining these with the 497 pre-existing OpenStreetMap rooms yields 23,146 room polygons across 5,465 building-part floors. The remaining floors may contain only circulation or tenant observations. In the generated street view and building interiors the amount of detail varies with the available survey.

## Source and credit

* The [3D Indoor Map](https://data.gov.hk/en-data/dataset/hk-landsd-openmap-3d-indoor-map) comes from the **Lands Department, Government of the Hong Kong Special Administrative Region**, via **DATA.GOV.HK** and the [CSDI catalogue](https://portal.csdi.gov.hk/geoportal/?datasetId=landsd_rcd_1671437329821_60808). The Government and relevant organisations retain their intellectual property rights in the supplied data. [DATA.GOV.HK terms of use](https://data.gov.hk/en/terms-and-conditions) allow free commercial and non-commercial reuse subject to the stated terms, including source identification and attribution. Keep these acknowledgements with copies. This game adapts the data for simulation.
* © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright), [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/), from the [Geofabrik Hong Kong extract](https://download.geofabrik.de/asia/china/hong-kong.html). The merged database includes OSM observations and the parent project's Lands Department and OSM building geometry. Retain the [project source notices](sources.md) and the ODbL notice for the derived database.
* No model archive, signed URL, contact detail or access credential is required at runtime. Business names are observations at the survey dates. They may change and do not imply endorsement.

## Rebuild from local inputs

Run from the repository root with the project's Python 3.12 virtual environment. The build uses the existing GIS dependencies, including Shapely 2.2, NumPy, pyproj and pyosmium. Keep the matching `data/blocks.hk`, `raw/hong-kong-latest.osm.pbf`, terrain inputs, `raw/index.json` and complete `raw/venues/<uuid>.zip` files locally. The separate `tools/venues.py` downloader owns the index and archives. The compiler runs offline and never requests missing inputs. It snapshots completed ZIPs once at the beginning of venue processing and ignores partial downloads and train stations.

To verify the shipped snapshot even after further downloads, run

```sh
.venv/bin/python tools/interiors.py --cache --replay data/indoor.sources.json \
  --output raw/venue-layout/replayed.hk --report raw/venue-layout/replay.json
cmp data/indoor.hk raw/venue-layout/replayed.hk
```

To include **all currently complete archives** and update the snapshot, run

```sh
.venv/bin/python tools/interiors.py --cache --manifest data/indoor.sources.json \
  --report raw/venue-layout/coverage.json
.venv/bin/python tools/letters.py
```

The second command regenerates both `data/letters.hk` and `data/letters.png` for newly observed text. Run it after any other label-producing imports. Omit `--cache` for a completely fresh import. The cache uses local, trusted Python pickles under `raw/venue-layout/cache`. It fingerprints the OSM extract, blocks, conversion code and each archive. It reuses projected geometry and compiled floors separately. When surveys overlap on a part and floor, the importer recomputes that floor with all its doors, walls and units. The legacy `raw/interiors-test/osm.pickle` is never read. Keep raw caches private.

## Reading the coverage figures

The snapshot records each archive by public UUID with its name, type and digest. `categories` compares the eligible catalogue with completed local archives and attached surveys. A missing, restricted or unmatched venue contributes no layout. The optional local report also lists each survey's part IDs, simulation levels, original short labels and rejection counts.

| Snapshot field | Meaning |
|---|---|
| `coverage.venues` | Surveys contributing at least one usable floor, including circulation-only floors |
| `coverage.venues_with_rooms` | Surveys contributing at least one retained room polygon |
| `coverage.rooms`, `coverage.shops` | New IMDF rooms and their retail or food-service subset |
| `coverage.named_shops` | Heuristic count excluding generic labels and unit numbers |
| `coverage.surveyed_doors` | Rooms assigned a nearby measured opening, sometimes adjusted along the edge for clearance |
| `merged.room_floors` | Distinct building-part and level pairs containing room polygons, across both sources |
| `merged.observed_floors` | All part floors with observations, including standalone tenant points, halls and doors |

## How the merge works

* Levels are aligned across wings using short names, ordinals and surveyed heights. G/F maps to zero even where ordinal zero denotes LG/F. A venue beginning at L1 or 1/F can use that as its street deck. Sparse ordinal jumps are compacted. Towers that restart numbering at very different podium heights use the common elevation datum. Mezzanines and concourses remain distinct where possible, so the integer HUD can differ from a venue's own numbering.
* The importer joins occupants by anchor and unit IDs. It omits restricted venues and levels, nonpublic and domestic rooms, staff-only spaces, service plant, private workshops and controlled entrances. It retains public-facing functions, shopping units, circulation, lift and stair locations. A washroom needs an approach facing mapped shared circulation. A housing block in the catalogue's `resort` group needs an identified public use on a floor for that floor to qualify. The source does not establish a right of entry to any property.
* WGS84 geometry is projected to the game's HK1980 metre frame. The building index ranks candidate parts by overlap with each deck. Adjacent parts keep their own wings. A unit crossing a seam has one owner. Curves are simplified after projection, clipped to their part and checked at game precision. The pack supports one exterior ring per polygon. Corridors around courtyards are partitioned into adjoining rings. For a large store surrounding a mapped public lift or passage, a short walkable cut can preserve the store and expose the core. It must leave at least 92% of the unit area. Other substantial internal voids are omitted with their enclosing unit. An incomplete wing must not replace the whole walkable shell.
* OSM room boundaries, mapped passages, walls and doors have precedence. A contained OSM tenant can supply a shop label. A separately modelled retail podium in a shopping-centre survey can use mall furnishings even if the whole building is tagged as residential or commercial. This exception only applies where there is no OSM room survey on that part.
* Spatial indexes match pedestrian opening midpoints to nearby edges and test room depth, outward clearance, other units and the main walkable component. A suitable facing edge can be estimated if a usable surveyed door is absent. In the residential `resort` group, a measured, viable entrance is required. Independent street shops there can face disconnected lobbies. Some small stalls, clipped fragments and disconnected rooms have no safe approach and are omitted.
* The client still infers missing bays, openings, fixtures, decor and vertical movement from the game seed. It can generate scenery in areas with no public survey. A civic market can retain an OSM office building classification. Matching shopping podia and upper towers can share floors through the client's existing join. Other parts have independent entrances. These reconstructions should not be used for real-world access or navigation.

## Verification

```sh
.venv/bin/python tools/interiors.py --cache --osm-only --output raw/venue-layout/osm.hk
.venv/bin/python tests/venues.py --pack data/indoor.hk \
  --baseline raw/venue-layout/osm.hk --manifest data/indoor.sources.json --examples
g++ -std=c++17 -O2 -Isrc -Ithird_party tests/interiors.cpp src/images.cpp \
  -lglfw -lGLEW -lGL -lSDL2 -o raw/venue-layout/interiors
raw/venue-layout/interiors --mapped --audit --world
xvfb-run -a .venv/bin/python tests/venues_walk.py build/harbour
```

The Python checks cover synthetic access restrictions, archive joins, floor alignment, split wings, courtyards, cache invalidation, door selection and OSM precedence. The binary audit compares every original survey observation and checks any absorbed tenant point against the retained room's name, type, floor and polygon. It also checks block anchors, clipping, overlap and the manifest. The optional `--examples` check expects twelve public units on their sampled floors in the published snapshot.

The native tests build real plans, check mapped approaches against the exit component and sample walking. The full world pass checks every ground-floor spawn. The final command uses the built game to walk nine venues at quality zero, report frame times and compare same-seed and changed-seed frame hashes on one renderer.

For manual checks, start on foot at a pose below, press E and change floors with Page Up or Page Down. Alternatively append `--floor N` to enter the specified simulation level directly.

| Entry | Arguments | Surveyed example |
|---|---|---|
| The Peak Galleria | `--ground -1463.8387 5321.7822 -2.8034 0` | 1/F, 皇玥 / Imperial Patisserie |
| Hysan Place | `--ground 2003.7686 4321.0811 -2.1810 0` | 1/F, Aesop and 8/F, game floor 9, 誠品書店 / Eslite Bookstore |
| apm | `--ground 6226.5825 698.2740 -2.7022 0` | Concourse, game floor 1, 周大福 / Chow Tai Fook |
| MOSTown | `--ground 6925.1143 -11689.7383 2.8404 0` | 2/F, 美心西餅 / Maxim's Cakes |
| Kwun Chung Market | `--ground 410.2230 1581.3549 -1.6364 0` | G/F, fish stalls |
| Po On Road Municipal Services Building | `--ground -636.5641 -2106.2832 -0.8764 0` | B1, numbered market stalls |
| Pei Ho Street Municipal Services Building | `--ground -404.9780 -1169.4393 2.2659 0` | G/F, newspaper kiosks |
| COS Centre | `--ground 6015.6211 900.5557 -0.6912 0` | G/F, Dragon City Cafe |
| City Gallery | `--ground -263.7729 4018.8474 -2.8594 0` | 1/F, 展覽場地 / Exhibition Venue |
| Youth Square | `--ground 7411.0186 6184.6196 1.6820 0` | LG1, game floor −1, 觀眾席 / Auditorium |
| The Salisbury (YMCA of Hong Kong) | `--ground 642.1985 2647.2385 1.4979 0` | G/F, 理髮店 / Barber Shop |
