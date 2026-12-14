# Ground photography, parks and playing fields

## What the camera sees

The outer landscape uses a 20 m sample of the Lands Department [DOPM100-L0 aerial map](https://data.gov.hk/en-data/dataset/hk-landsd-openmap-orthophoto-map-of-hong-kong). A higher-resolution layer covers 71 selected sheets across the territory, including every station area. Their combined extent is 798.75 km², including water. Coverage has gaps outside these areas. The game positions the 2025 [True Digital Orthophoto](https://data.gov.hk/en-data/dataset/hk-landsd-openmap-true-digital-orthophoto) on the same Hong Kong 1980 grid as the terrain. The game uses 2.5 m samples for medium-distance ground colour. The 71 JPEG sheets in the game occupy 33.73 MB. The [manifest](../data/district/sources.json) records the source sheet, archive checksum, position in metres and the derived file checksum for each image.

A three-by-three texture array holds only nearby sheets. When crossing a sheet boundary, the incoming row or column replaces the one behind the viewer. An 18-texel overlap allows the mip filters to sample across boundaries. The shader uses explicit gradients, fades the high-resolution layer near its edge and corrects for different exposure in the two products. In high drone views the camera adapts its near plane to retain depth precision at the ground. Near façades the near plane returns to first-person range. On foot the close surfaces are shaded mesh geometry with separate road, paving, grass and trail materials. Orthophotos can contain baked shadows, an older structure or an object that is absent from the model.

## Gardens and the harbour edge

From the same imagery, `tools/gardens.py` extracts likely crowns by comparing green against red and blue in several neighbourhoods. It discards candidates in buildings, roads, paving, mapped park features, near known specimens and at station entrances. There are 163,392 additional tree locations and 17,853 shrub locations. These are estimates, separate from the public inventory. Some may be shadows, decorative green surfaces or vegetation which has since changed. The seed sets the resulting tree form. See also [estate walls and gardens](estates.md).

The central harbour uses two 2,048 × 1,024 m windows from T11-SW-B at 0.5 m per texel, stored in eight strips in `data/basin/`. Balanced, High and Ultra load only strips within reach of the shader. Each strip includes an extra 16 rows at each shared seam so the JPEG decoder reconstructs the original chroma. Those rows are removed before any resizing or GPU upload. The two banks use different eastings. The image stays resident across a nearby shop entrance, and is released on moving away from the harbour or switching to Fast. The shoreline mesh cuts through 5 m terrain cells at coastline and pier boundaries from © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright). Around 67.8 km of edge appears as seawall geometry. Player support uses the same clipped cell faces as the renderer. The mesh checks measure consistency within the model. Ground survey accuracy and outlying piers beyond the central harbour coverage remain unverified.

Find **Avenue of Stars** (星光大道) and **East Coast Boardwalk** (東岸板道) under **Sights** on the map. The compiler joins outdoor pedestrian survey lines over water, preserving measured heights through junctions and matching the ground where a path reaches shore. Existing bridge decks keep their own stairs and ramps. Railings follow exposed edges and leave matching openings at shared landings. The generated widths, piles and finishes are estimates. Walking directions, map pins and player contact use the fitted surfaces. Vehicles retain the road and bank elevations.

The [Central Harbourfront carnival](https://www.aiacarnival.com/getting-here) is a seasonal reconstruction. Its tents, kiosks and decorative rides are placed from the 2025 aerial view and filled out procedurally. The game keeps them in place year-round. The Observation Wheel is animated. A ride follows one of the same 42 cabin positions that are drawn for an observer on the ground. Press **P**, choose **Observation Wheel**, then use **E** to board or return to the pier and **T** to toggle faster time.

## Park inventory

The [LCSD inventory of trees in major parks](https://data.gov.hk/en-data/dataset/hk-lcsd-csdi-tree-information-major-parks), supplied by the Leisure and Cultural Services Department, Government of the Hong Kong Special Administrative Region, gives the original grid coordinates and scientific name for each specimen. One duplicate position was dropped. Harbour stores 29,873 distinct locations in 29 named park areas. This includes palms in Victoria Park and trees in Kowloon Park, Hong Kong Park, Tuen Mun Park and the Zoological and Botanical Gardens.

The inventory omits heights, trunk diameters and crown widths. The compiler draws these together from the [Highways Department tree inventory](https://data.gov.hk/en-data/dataset/hk-hyd-csdi-tree-hyd) by genus, using a related growth form if the sample is small. A tree's position and species give a reproducible key. The game seed controls its appearance. The 3,801 identified palms have a separate tapered, three-dimensional frond model with articulated leaflets nearby. Other trees share the trail vegetation system. Adjacent street and OSM trees are suppressed where they would duplicate these locations.

© [OpenStreetMap contributors](https://www.openstreetmap.org/copyright) supply the polygons, sports and tagged surfaces. The compiler accepts 2,589 outdoor playing fields with a recognizable sport and a plausible rectangular footprint. It fits the long side and draws procedural linework, goals, nets and boards. Tags take precedence over generated colours. Ground-level data also include 289 nearby barriers and 378 outdoor pool outlines. Court fixtures, water surfaces, colours and planting dimensions are approximations. The pool surface is visual only. Omitted features include pitches with uncertain sport, several sloping sites and many rooftop or podium facilities.

## Rebuild and verify

The standard game and browser package use the checked-in assets with no network calls. Rebuilding the photographic layer from source needs GDAL, a Python environment with Rasterio, Pillow and NumPy, and several GB of temporary space. Archives are removed after reduction by default. To retain them, add `--keep-archives`. If a transfer is interrupted, rerun the download command. It reuses completed GeoTIFFs.

```sh
python tools/district_photo.py
python tools/district_photo.py --cache
python tests/district.py
python tools/harbour_photo.py
# The garden compiler also needs the existing landscape and street surveys.
python tools/gardens.py
# Reuse the terrain, shoreline and the paths, streets, blocks and
# structures packs. Rebuild structures and routes after survey changes.
python tools/quays.py
ctest --test-dir build -R 'gardens|quays|waterfront|atlas' --output-on-failure
```

The park compiler requires the original PBF, the terrain grid, the measured tree inventory and the generated building pack described in [sources](sources.md). It uses the grid coordinates from the source table to avoid rounding to the GeoPackage display precision.

```sh
python tools/survey.py trees
python tools/parks.py
cmake --build build --target harbour_parks
ctest --test-dir build -R '^parks$' --output-on-failure
```

The image test verifies the archive manifest, checks 45 adjoining sheet pairs for colour discontinuities and verifies the 54 possible texture windows, including along outer borders. The park test checks feature bounds, emits all detailed geometry, validates indices and coordinates, and checks for missing court, pool and net materials.

## Try the same views

```sh
./build/harbour --ground 2525 4005 -.619 -.076 --weather 1 --fov 54
./build/harbour --at 2401 37 4303 .233 -.18 --drone --weather 4 --fov 56
./build/harbour --at 2490 88 4338 -.64 -.58 --drone --weather 1 --fov 57
```

## Residential blocks and roof detail

Run `.venv/bin/python tools/roofs.py` from the project root after preparing the building pack and the OpenStreetMap PBF. The tool matches the highest overlap from closed tagged OSM ways to each ground footprint. A roof shape needs at least 55% intersection over union. The output pack adds 34,779 annotations to 2,722 tiles. Houses, terraces and similar low-rise homes receive entrance doors, projecting sills and domestic glazing. The 34,084 matches include 22,728 readable OSM house numbers. The match excludes registered shops.

The building's height constrains the ridge. The generator clips each triangle of the footprint at the roof planes and caps the walls at the eaves. Roof heights and materials come from OSM where supplied. Pitch, local finish, service room, cooling unit and tank choices otherwise come from the shape of the parcel and a stable seed. The 26 solar arrays and five helipads require a mapped outline at least 85% supported by the building footprint. The inferred layouts are illustrative.

On a flat roof with no recorded finish the longest edge sets the direction of the pavers, sealed joints or membrane laps. An inferred drainage line runs inside the parapet. The shader and the physical scupper mouths share the same spacing along the edge. The wet surface uses local roughness and normal changes around the inlets. This visual estimate preserves the surveyed roof height.

The [equipment fitter](../src/roof_tanks.hpp) keeps water tanks, supports and supply pipes inside a rectangle inscribed on the service roof. The rooftop aerial gets a separate strip before the tanks are sized. The three storage shapes are single drums, paired reservoirs and sectional panel tanks. Adjacent walls, towers sharing a podium, elevated routes and mapped fixtures reserve space in three dimensions. The generator tries a smaller pad or the next candidate when one is blocked. Mapped rooftop hardware takes priority and keeps its original location.

`harbour_roofs` checks observed fixtures, address and coverage counts, levels and projected area for 2,953 non-flat roofs, plus a sample of 4,146 machinery placements. The test also checks 1,120 equipment fits on rotated roof decks and verifies gutter coordinates in both ring windings. The aerial geometry only streams when the viewer gets above the local ground and the detail preset allows it.

For a close roof view use `--at -235.837 48.85 -1360.18 1.7865 -.356709 --fov 52 --quality 3` at Hing Wah Building. The paired tanks on Tak Wong Building are visible at `--at -207.557 53.45 -1320.39 -1.34537 -.356709 --fov 52`. The optional `harbour_scenery_clearance --all` scan checks 16,904 eligible central roofs for obstacles above their mounting pads.
