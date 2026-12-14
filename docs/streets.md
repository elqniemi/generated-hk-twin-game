# Elevations and street details

All coordinates are in metres in the Hong Kong 1980 grid, relative to 835000 E, 820000 N. Positive X points east and positive Z points south. Vertical coordinates use Hong Kong Principal Datum. The game reads a compressed 5 m grid for nearby ground and a 20 m sample of that same surface for distant terrain.

## Terrain

The source [3D-BIT00](https://data.gov.hk/en-data/dataset/hk-landsd-openmap-development-hkms-digital-3d-bit00/resource/678ff128-5a85-4268-9f4f-986c174894d1) archives separate terrain, infrastructure and individual buildings. The terrain importer reads the terrain mesh members from all 3,295 sheets. It rasterises the triangles before applying an OpenStreetMap coastline mask and adjusting road corridors to surveyed outdoor walk elevations. The older 5 m digital terrain model fills missing samples.

The height field is smoothed in the road corridors with an upper and lower slope envelope. Eighteen pairs of bridge approaches in this snapshot also needed local corrections. The road renderer clips asphalt, lane paint and crossings to the ground triangles used for collision. This prevents a road from disappearing through a convex slope or hanging above a concave one.

The final pass in `tools/urban_grade.py` checks dense street blocks and station approaches. A road grade influenced by a distant hillside can leave an abrupt step across a narrow alley. When several outdoor path measurements agree with the bare terrain survey, the pass uses them to correct the street profile. It then distributes the change across nearby ground, allowing more adjustment below buildings than along footpaths. Station thresholds, arrival points, bridge approaches, tunnel mouths, tram and bus corridors and low coastal banks stay fixed.

The generator checks both triangles of each affected 5 m cell after rounding heights to decimetres. It rejects changes that introduce a 45° slope in a previously gentler cell. Existing steep banks can remain where adjacent levels cannot be reconciled. Run `build/harbour_urban_grade` to check the packed ground around eight station entrances or groups of entrances and walk the passage between Central D2 and D1 in both directions.

## Bridges

The importer reads 806 separate infrastructure meshes. The deck solver intersects their surface triangles with the mapped roadway and fits the elevations along connected OSM ways. Intersections on separate levels remain independent. Of 79,702 sampled road vertices in the current bridge graph, 18,790 intersect a matching survey triangle. Other deck elevations use the approaches, nearby mesh observations, terrain and slope constraints. Bridge walls, girders and piers are generated. Some estimated decks still touch a steep hillside, and closely stacked interchange profiles may be ambiguous.

Pedestrian structures prefer the separate 3D pedestrian network. Their geometry includes stairs and ramps that can exceed the slope limits for vehicle streets. The game omits duplicate OSM footways that would otherwise be drawn over those structures.

### Flyover joins and clearance

A junction outline can wrap around a whole interchange. The OSM import excludes these outlines and traffic islands from the service road network. On paired one-way bridges the street compiler checks for a lane count that includes both directions. It splits that count only when the spacing between the two mapped axes and the continuing lanes on a connected span agree. This keeps the Waterloo Road ramp out of the street beside it.

The flyover compiler fits 228 forks and merges to a shared cross section. At 81 of them a lane starts or ends. It connects the road graph across tile boundaries and applies vertical constraints at intersecting roadways, railways and pedestrian bridges. The road-to-road target is 6 m between surfaces, including room for the 71 cm structural slab. The rail target is 7.25 m above the track. Measured walkway levels and roof status decide whether a road goes over or under a footbridge. OSM layers order stacked decks.

When a short bridge tag cannot fit the climb, the compiler follows connecting roads back towards grade and splits out the elevated part of each approach. Junctions shared with unchanged surface streets stay pinned. The two arms of a fork rise together while their lanes overlap. At a steep abutment the solver checks the height of the lower carriageway at its edge so an uphill bank outside the crossing does not force the ramp through its neighbour. A parallel street can also pass under the outside lane without crossing the centreline.

An independent pass checks the left, centre and right portions of through streets at intervals of at most 75 cm and rejects surface gaps below 5.45 m. It repeats the check for stacked flyovers, using the lower deck's fitted height. These distances include the slab. The check excludes service lanes and shared junctions. Survey gaps, private parking ramps and multi-storey car parks can still have ambiguous heights.

The asphalt, shoulder markings, parapets and collision boundaries share each taper. Guardrails open where another arm joins at the same height and stop as the abutment meets the street. Pier footprints must clear the street survey, lower decks, track reserve and public boardwalks. The generator moves a support along the span or leaves a span open if the support would block traffic. Clearance underneath a deck limits lamp height. Lamps projected onto a traffic lane are omitted when the centreline and pavement surveys agree that they would stand inside the carriageway. Driving guidance and the bus lane fitter read the same deck profiles as the renderer.

After rebuilding the road, pedestrian structure and street surveys, run these steps from the repository root with the cached ground grid, source OSM extract and traffic circuits available. The [surface transit notes](surface_transit.md#rebuilding-and-checking) cover first-time setup of the bus feed.

```sh
.venv/bin/python tools/rail_profiles.py
.venv/bin/python tools/highways.py
.venv/bin/python tools/routes.py
cmake --build build --target harbour_clearance harbour_surface_fit harbour_highways
build/harbour_clearance data/vehicles.hk
.venv/bin/python tools/surface_transit.py --cache --fit build/harbour_surface_fit
build/harbour_highways
```

The highway test drives both levels of Gloucester Road, checks the camera against the underside of the Arsenal Street Flyover and follows both arms of a Wan Chai merge. It covers the outside lanes in Tsuen Wan, Light Rail and highway crossings in Yuen Long, the parallel street at Waterloo Road, the Po Kong slip road and the ground transitions at both ends of several flyovers.

## Pavement, markings and signs

Ground-level pavement polygons identify the carriageway, footpath, vehicular entrances, cycle tracks and refuge islands. The compiler keeps their interior rings, clips features to 160 m tiles and stores horizontal coordinates in 2 cm steps. The runtime samples the same terrain triangles for surface rendering and foot height. Kerbs have vertical faces. Surface classes select asphalt, concrete, clay brick, granite, and interlocking paver materials. The surface grid used by the walker remains available when the game drops distant visual details.

Ground-level traffic drawings supply the geometry of lane separators, box junctions, crossing bars, stop lines, some island tactile paving, arrows, signals and pedestrian railings. The red, amber and green cycle is simulated. The compiler also records lampposts, gratings, manholes, roadside planter walls and trees. Tree crowns, trunks and species groups use the inventory measurements where available. Heights, surface wear, fixture shapes and planting details still require reconstruction. OSM road widths, lanes, travel direction, crossings and land cover fill in gaps. Bridge decks use a separate height profile.

The source of the 31,119 bilingual plate locations is the Highways Department. The compiler finds the closest centreline with a matching normalized street name within 53 m, obtains both names there and estimates bearing from the local tangent. It collapses repeated and full-width spaces before glyph lookup. This avoids assigning a nearby intersecting road's name. Unmatched records are omitted. Some positions come from the fallback junction rules where the survey is absent. See the [data credits](sources.md) and [Transport Department manual](https://www.td.gov.hk/en/publications_and_press_releases/publications/tpdm/index.html).

### Side and back lanes

The [pavement survey](https://data.gov.hk/en-data/dataset/hk-hyd-csdi-pavement-polygon) records a separate finish for 1,531 of the 1,541 ground-level side and back lanes in this edition. The game uses rigid concrete on 1,327 lanes, pavers on 190 and asphalt on 14. Ten work sites retain the generic finish. The longest edge of each lane sets the direction of the joints before the compiler splits the polygon into tiles. All finishes share the surveyed lane footprint and height.

The compiler reads 23,437 ground-level lines from the [surface channel inventory](https://data.gov.hk/en-data/dataset/hk-hyd-csdi-surface-channel). On surveyed footpaths, side lanes and cycle tracks, the renderer clips the ironwork to the paving, preserves island holes and follows the same terrain triangles as the adjoining surface. The channel position is measured. The width, finish and fittings are estimates based on Highways Department drawings [H3156B](https://www.hyd.gov.hk/en/technical_references/standard_drawings/hyd_standard_drawings/doc/section_3/pdf/h3156b.pdf), [H3118C](https://www.hyd.gov.hk/en/technical_references/standard_drawings/hyd_standard_drawings/doc/section_3/pdf/h3118c.pdf) and [H3116A](https://www.hyd.gov.hk/en/technical_references/standard_drawings/hyd_standard_drawings/doc/section_3/pdf/h3116a.pdf). The half-metre modules use oblique bars on pedestrian surfaces and square apertures on cycle tracks. Gully and inspection cover centres come from separate point surveys. Their openings follow the nearest channel or kerb. The slots and raised edges are shaded on the fitted surface, so they add no bumps to walking or driving.

Where the two surveys overlap, the compiler keeps the original channel path. The local renderer trims the visible metal against occupied building footprints at street level. A raised podium can still span a channel. Gullies interrupt the smaller slots, and a lamp touching a channel receives a fitted collar. Road lines, crossing bars and directional arrows leave an unpainted strip around surveyed gully frames and inspection covers. If a marking reaches a tile edge, the renderer also checks the neighbouring survey for a frame that crosses the seam.

To inspect both channel runs and the concrete finish in Mong Kok, start on foot and look towards the far opening. Turn slightly right to face down the passage. The second view looks along a clay-paved lane in Tsim Sha Tsui.

```sh
build/harbour --ground 540.466 18.552 2.788 -.289 --weather 5 --time 17 --fov 62
build/harbour --ground 727.36 2558.72 1.286 -.289 --weather 5 --time 17 --fov 62
```

### Rebuilding the ground-level survey

Run from the root with GeoPandas, Shapely 2.1 or later, NumPy, pandas, pyogrio and an OpenFileGDB-capable GDAL installed.

```sh
python tools/survey.py names plates trees lamps channels drains manholes planters pavement aids
python tools/streetscape.py
python tools/letters.py
```

Source archives, intermediate layers and the glyph inventory stay under `raw/surface/`. The tiled result is `data/streetscape.hk`. Use `--refresh plates` on the second command to recompile the plate layer and reuse other cached layers. Public datasets can change between editions.

## Street lamps

The [Highways Department survey](https://data.gov.hk/en-data/dataset/hk-hyd-plis-lamppostdata) supplies the positions and serials on 144,995 posts. Lamp models, colours and output are estimates. District and location group the fixtures so that adjacent lamps on one street tend to match. Posts added from the fallback road network have no survey serial.

Placement retains each survey position where the mast clears traffic, walking routes, railways and station approaches. The current pack keeps 136,135 mounts. It retains all serials and draws one mast where two 28 cm base plates would overlap. A second check aims the bracket at the nearest street or path, including segments from adjoining tiles. It turns or shortens the bracket around structures, trees, occupied lanes and neighbouring poles. A confined site can take a downlight directly on top. The same compact index supplies the lamp pose at a distance and through apartment windows. A knocked-down post loses its light, even at long range.

After refreshing the street survey, highway and terrain fits, scenery and traffic, regenerate the index from the root with the original lamp CSV available. The compiler checks the position and sequence of every record against the street pack.

```sh
cmake --build build --target harbour_lamp_fit
.venv/bin/python tools/luminaires.py --fit build/harbour_lamp_fit
cmake --build build --target harbour_night harbour_roadside
build/harbour_night --all
build/harbour_roadside
```

## Regression test

Run `build/harbour_lane_drainage` to check a sloping test patch with a kerb, an interior hole and a cycle track. It also walks six real passages in both directions in Central, Mong Kok, Tsim Sha Tsui and Sham Shui Po, including the narrow passage beside lamp AF3549. It checks the tile join between the two pieces of channel PP1520129I, the footprint of Yau Shing Commercial Centre, two gully frames on the yellow line near D’Aguilar Street and a frame shared by two tiles in Sham Shui Po. Use `build/harbour_lane_drainage --all` for a territory-wide sweep of active tiles. It checks terrain support, finite texture coordinates, triangle areas and paint clearance against the cover observations on either side of each tile edge.

Run `build/harbour_streetscape` to validate every tile, both languages of all surveyed plates, and a distributed sample of generated surfaces. Run `build/harbour_street` from the repository root. The test scans the packed game data, samples the interpolated road surfaces, checks continuity across bridge chunks, checks glyph coverage and tests walking above and beneath a bridge. It does not check every possible walking route or verify the ground truth of inferred geometry.

## Bus stop furniture

`tools/stop_flags.py` reads the [Hong Kong OSM extract](https://download.geofabrik.de/asia/china/hong-kong.html) used by the street compiler. The offline table contains 10,840 stops and 45,195 stop and route pairs. At 10,303 sites at least one route number came from the stop's `route_ref` tag or a direct route relation membership. There are 26,959 pairs with a single observed terminus. A flag shows up to twelve route numbers. Where a destination is missing or ambiguous, the lower card repeats the local stop name. The simulation makes no prediction of service times.

The round flags, pole-mounted codes and glass-covered information cases use procedural dimensions and generic lettering. [Street photography on Sai Yeung Choi Street South](https://www.trip.com/travel-guide/attraction/hong-kong/sai-yeung-choi-street-s-98954/) and [Citybus signs in Mong Kok](https://www.itjigoku.com/entry/cb-na21) informed the proportions. The meshes use the recorded stop coordinates and orient towards the adjoining carriageway. The reference photographs are not included in the world.

Of the stops marked with a shelter, 2,405 get roof structures and 232 share a roof with an adjacent stop within 4.12 m. A tagged separate shelter is not automatically placed over the pole. Seats and tactile paving require positive tags. The source does not describe the complete footprint, angle or support placement of every shelter. An untagged stop can be missing real street furniture.

To regenerate the table and lettering after updating the street extract, run these from the project root.

```sh
.venv/bin/python tools/stop_flags.py
.venv/bin/python tools/letters.py
build/harbour --ground 552 -101.4 2.935 .2 --weather 1 --fov 38
```
