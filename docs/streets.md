# Elevations and street details

All coordinates are in metres in the Hong Kong 1980 grid, relative to 835000 E, 820000 N. Positive X points east and positive Z points south. Vertical coordinates use Hong Kong Principal Datum. The game reads a compressed 5 m grid for nearby ground and a 20 m sample of that same surface for distant terrain.

## Terrain

The source [3D-BIT00](https://data.gov.hk/en-data/dataset/hk-landsd-openmap-development-hkms-digital-3d-bit00/resource/678ff128-5a85-4268-9f4f-986c174894d1) archives separate terrain, infrastructure and individual buildings. The terrain importer reads the terrain mesh members from all 3,295 sheets. It rasterises the triangles before applying an OpenStreetMap coastline mask and adjusting road corridors to surveyed outdoor walk elevations. The older 5 m digital terrain model fills missing samples.

The height field is smoothed in the road corridors with an upper and lower slope envelope. Eighteen pairs of bridge approaches in this snapshot also needed local corrections. Cliffs outside the road corridors retain the surveyed relief. The road renderer clips asphalt, lane paint and crossings to the ground triangles used for collision. This prevents a road from disappearing through a convex slope or hanging above a concave one.

## Bridges

The importer reads 806 separate infrastructure meshes. The deck solver intersects their surface triangles with the mapped roadway and fits the elevations along connected OSM ways. Intersections on separate levels remain independent. Of 79,702 sampled road vertices in the current bridge graph, 18,790 intersect a matching survey triangle. Other deck elevations use the approaches, nearby mesh observations, terrain and slope constraints. Bridge walls, girders and piers are generated. Some estimated decks still touch a steep hillside, and closely stacked interchange profiles may be ambiguous.

Pedestrian structures prefer the separate 3D pedestrian network. Their geometry includes stairs and ramps that can exceed the slope limits for vehicle streets. The game omits duplicate OSM footways that would otherwise be drawn over those structures.

### Flyover joins and clearance

After rebuilding the roads and street survey, run `python tools/highways.py` from the repository root with the cached ground grid available. It writes `data/highways.hk`. The overlay uses each way ID and its starting distance to keep the surface, deck collision, pedestrian routes and map in agreement.

The compiler fits 228 forks and merges to a shared cross section. At 81 of them a lane starts or ends. The road, shoulder lines, barriers and collision boundary taper together. Both edges must advance through every section, including on the inside of a turn. The compiler checks proposed pier footprints against street polygons and lower decks, moves supports along the span where possible and leaves a span open if the support would block traffic. Clearance underneath a deck limits lamp height. Near the level part of a ramp, railings and planter edges are clipped to leave the approach clear.

The crossing on Gloucester Road uses an estimated smooth crest with both ground connections preserved. The extra rise reaches 5.85 m. These fits are game geometry. Complicated junctions and forks with incompatible widths can still have overlapping surfaces. The `highways` test drives over and under this crossing and follows two separate approaches through the eastern junctions.

## Pavement, markings and signs

Ground-level pavement polygons identify the carriageway, footpath, vehicular entrances, cycle tracks and refuge islands. The compiler keeps their interior rings, clips features to 160 m tiles and stores horizontal coordinates in 2 cm steps. The runtime samples the same terrain triangles for surface rendering and foot height. Kerbs have vertical faces. Surface classes select asphalt, concrete, clay brick, granite, and interlocking paver materials. The surface grid used by the walker remains available when the game drops distant visual details.

Ground-level traffic drawings supply the geometry of lane separators, box junctions, crossing bars, stop lines, some island tactile paving, arrows, signals and pedestrian railings. The red, amber and green cycle is simulated. The compiler also records lampposts, gratings, manholes, roadside planter walls and trees. Tree crowns, trunks and species groups use the inventory measurements where available. Heights, surface wear, fixture shapes and planting details still require reconstruction. OSM road widths, lanes, travel direction, crossings and land cover fill in gaps. Bridge decks use a separate height profile.

The source of the 31,119 bilingual plate locations is the Highways Department. The compiler finds the closest centreline with a matching normalized street name within 53 m, obtains both names there and estimates bearing from the local tangent. It collapses repeated and full-width spaces before glyph lookup. This avoids assigning a nearby intersecting road's name. Unmatched records are omitted. Some positions come from the fallback junction rules where the survey is absent. See the [data credits](sources.md) and [Transport Department manual](https://www.td.gov.hk/en/publications_and_press_releases/publications/tpdm/index.html).

### Rebuilding the ground-level survey

Run from the root with GeoPandas, Shapely 2.1 or later, NumPy, pandas, pyogrio and an OpenFileGDB-capable GDAL installed.

```sh
python tools/survey.py names plates trees lamps drains manholes planters pavement aids
python tools/streetscape.py
python tools/letters.py
```

Source archives, intermediate layers and the glyph inventory stay under `raw/surface/`. The tiled result is `data/streetscape.hk`. Use `--refresh plates` on the second command to recompile the plate layer and reuse other cached layers. Public datasets can change between editions.

## Regression test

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
