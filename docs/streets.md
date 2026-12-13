# Elevations and street details

All coordinates are in metres in the Hong Kong 1980 grid, relative to 835000 E, 820000 N. Positive X points east and positive Z points south. Vertical coordinates use Hong Kong Principal Datum. The game reads a compressed 5 m grid for nearby ground and a 20 m sample of that same surface for distant terrain.

## Terrain

The source [3D-BIT00](https://data.gov.hk/en-data/dataset/hk-landsd-openmap-development-hkms-digital-3d-bit00/resource/678ff128-5a85-4268-9f4f-986c174894d1) archives separate terrain, infrastructure and individual buildings. The terrain importer reads the terrain mesh members from all 3,295 sheets. It rasterises the triangles before applying an OpenStreetMap coastline mask and adjusting road corridors to surveyed outdoor walk elevations. The older 5 m digital terrain model fills missing samples.

The height field is smoothed in the road corridors with an upper and lower slope envelope. Eighteen pairs of bridge approaches in this snapshot also needed local corrections. Cliffs outside the road corridors retain the surveyed relief. The road renderer clips asphalt, lane paint and crossings to the ground triangles used for collision. This prevents a road from disappearing through a convex slope or hanging above a concave one.

## Bridges

The importer reads 806 separate infrastructure meshes. The deck solver intersects their surface triangles with the mapped roadway and fits the elevations along connected OSM ways. Intersections on separate levels remain independent. Of 79,702 sampled road vertices in the current bridge graph, 18,790 intersect a matching survey triangle. Other deck elevations use the approaches, nearby mesh observations, terrain and slope constraints. Bridge walls, girders and piers are generated. Some estimated decks still touch a steep hillside, and closely stacked interchange profiles may be ambiguous.

Pedestrian structures prefer the separate 3D pedestrian network. Their geometry includes stairs and ramps that can exceed the slope limits for vehicle streets. The game omits duplicate OSM footways that would otherwise be drawn over those structures.

## Markings and signs

The compiler uses OSM road widths, lane tags and travel direction. Missing widths use class-specific defaults. Street plates show mapped names, with actual English and Chinese strings on separate lines where available. Positions are inferred by testing clearances at junctions. The data distinguishes ordinary zebra crossings, signalised pedestrian crossings and vehicle stop lines. Paint breaks at junctions and retains its metric spacing across tile boundaries. The [Transport Department overview](https://www.td.gov.hk/en/transport_in_hong_kong/pedestrians/pedestrian_crossing_facilities/at_grade_pedestrian_crossings/index.html) describes local crossing markings.

## Regression test

Run `build/harbour_street` from the repository root. The test scans the packed game data, samples the interpolated road surfaces, checks continuity across bridge chunks, checks glyph coverage and tests walking above and beneath a bridge. It does not check every possible walking route or verify the ground truth of inferred geometry.
