# Residential walls, gates and gardens

The [estate pack](../data/estates.hk) covers clusters of low-rise homes on 21 map sheets, including Fairview Park and Hong Lok Yuen. The checked-in build occupies 792,405 bytes across 218 game tiles. It contains 17,147 wall runs, 4,840 fence runs, 5,454 gate openings, 5,193 inferred yard surfaces, 3,520 gate-to-door links, 5,352 planting groups and 524 wells for existing garden trees. Counts reflect clipping and joins. A single mapped wall can yield several runs.

## Sources and credit

The **Lands Department, Government of the Hong Kong Special Administrative Region** supplies the [iB1000 Digital Topographic Map](https://data.gov.hk/en-data/dataset/hk-landsd-openmap-development-hkms-digital-b1k) through [DATA.GOV.HK](https://data.gov.hk/) and the [CSDI Portal](https://portal.csdi.gov.hk/geoportal/?datasetId=landsd_rcd_1637223748322_25497). The [File Geodatabase data dictionary](https://open.hkmapservice.gov.hk/OpenData/opendata_static/resources/resources_iB1000_FGDB.zip) defines the CartoBuildingLine codes. The importer keeps existing features marked WL for free-standing walls, F for fences and GA for gates. Each source link below identifies one sheet in the [download script](../tools/estates_source.py).

The department also supplies building footprints, pedestrian networks, the 5 m terrain model and [2025 True Digital Orthophoto](https://data.gov.hk/en-data/dataset/hk-landsd-openmap-true-digital-orthophoto). The **Highways Department** supplies the [pavement](https://data.gov.hk/en-data/dataset/hk-hyd-csdi-pavement-polygon) and [tree](https://data.gov.hk/en-data/dataset/hk-hyd-csdi-tree-hyd) surveys. The **Leisure and Cultural Services Department** supplies the [park tree inventory](https://data.gov.hk/en-data/dataset/hk-lcsd-csdi-tree-information-major-parks). Intellectual property rights in the original government data remain with the Government of the Hong Kong Special Administrative Region and the respective rights holders. Reuse is subject to the [DATA.GOV.HK terms](https://data.gov.hk/en/terms-and-conditions). This derived game scenery has no government endorsement.

Street, park and building context includes © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright) via the [Geofabrik Hong Kong extract](https://download.geofabrik.de/asia/china/hong-kong.html). OpenStreetMap data and derived databases are available under the [Open Database License 1.0](https://opendatacommons.org/licenses/odbl/1-0/). See [source credits](sources.md) and [landscape notes](landscape.md) for the existing inputs.

## Reconstruction

The [compiler](../tools/estates.py) works in Hong Kong 1980 grid metres. It collapses a double-leaf gate symbol to its two hinge centres and leaves the opening clear. It joins short map seams and polygonizes the linework against building footprints. Only enclosed spaces adjoining eligible houses receive yard finishes. A plot is a visual approximation and conveys no ownership or access rights.

The compiler shifts some boundary vertices by up to 1.05 m and clips geometry to leave room for public route centrelines, estimated carriageway widths, surveyed pavements, entrances and street trees. It assigns at most one visible gate per front door. It checks grade, distance, line of sight and lateral clearance, then saves the chosen façade edge and side. House numbers come from the existing roof annotations. The private gates and fences are visual scenery and add no collision volumes.

Aerial greenness guides planting and lawn selection. The garden pack supplies existing crown positions. Additional shrubs favour inset corners clear of entries and existing crowns. The seed varies finishes, wall heights, rails, foliage, house colours and trim. Those details and the exact positions of doors, paths and pots are estimates. Narrow gaps, missing linework, imagery dates and steep ground can leave plots incomplete. The Fast preset simplifies shallow yards and limits planting detail to the immediate vicinity. Higher presets follow the terrain triangles and add coping, gate lamps, approach paving and close planting.

## Rebuild and check

The game uses the installed pack offline. To rebuild, keep the existing terrain array and game packs for blocks, roofs, streets, paths, parks, indoor features, metro and gardens. Use the same raw Highways Department layers and resampled 2 m orthophoto cache as the garden compiler. The preparation commands for missing inputs are `tools/survey.py pavement trees`, `tools/district_photo.py` and `tools/gardens.py`, run with the project Python environment. The imagery download is large.

From the project root, run the following with the project's GIS dependencies installed. GDAL needs read support for OpenFileGDB. The first command removes downloaded map archives after saving reduced line caches and source checksums in `raw/estatebuild`. The second supports `--study` to build a two-sheet sample in that directory.

```sh
.venv/bin/python tools/estates_source.py
.venv/bin/python tools/estates.py
g++ -std=c++17 -O1 -Isrc -Ithird_party tests/estates.cpp src/images.cpp -lglfw -lGLEW -lGL -lSDL2 -o raw/estatebuild/test-estates
raw/estatebuild/test-estates
```

The test builds meshes across all occupied tiles, verifies indices and finite positions, checks doorway matches and route clearances across adjacent tiles, and changes and resets the seed. The SHA-256 of this build is `490eacf02c038410e77dca7a5b3f3fa87f949cebbd85dae8dfda4facc04578db`. Rebuilding with updated surveys, reference packs or GIS tools can change the result.

## Source sheet checksums

The links serve the current data. These SHA-256 values identify the original FGDB archives used here.

| Sheet | Archive SHA-256 |
| --- | --- |
| [T11-NE-10D](https://open.hkmapservice.gov.hk/OpenData/directDownload?productName=iB1000&sheetName=T11-NE-10D&productFormat=FGDB) | `489a80768217cc7529159244e8a766ff9acc4113815a98d7d40529d453a83b17` |
| [T2-SE-11C](https://open.hkmapservice.gov.hk/OpenData/directDownload?productName=iB1000&sheetName=T2-SE-11C&productFormat=FGDB) | `78684be7e52b91eb84fa0fa1cedee1ee520c8a322edf0128b62b1d408388da2a` |
| [T2-SE-11D](https://open.hkmapservice.gov.hk/OpenData/directDownload?productName=iB1000&sheetName=T2-SE-11D&productFormat=FGDB) | `0c83981a136b1433a467c5e09d010676a2eb2c22111fdcd283682c19a7c890e6` |
| [T2-SE-12C](https://open.hkmapservice.gov.hk/OpenData/directDownload?productName=iB1000&sheetName=T2-SE-12C&productFormat=FGDB) | `b0d7bb7f417a6a66e9d3b4b052ba830bcdd15e4362aabf003adeb3a5dacda030` |
| [T2-SE-16A](https://open.hkmapservice.gov.hk/OpenData/directDownload?productName=iB1000&sheetName=T2-SE-16A&productFormat=FGDB) | `26ca4f5b475a05162c463654d52c2696f9819b8cf692aa6b3e8b9eeab08d02fc` |
| [T2-SE-16B](https://open.hkmapservice.gov.hk/OpenData/directDownload?productName=iB1000&sheetName=T2-SE-16B&productFormat=FGDB) | `0d90f03eb8e24fda0e66c15f686f7bb464f15db828640592dfbc4f42565719dd` |
| [T2-SE-16C](https://open.hkmapservice.gov.hk/OpenData/directDownload?productName=iB1000&sheetName=T2-SE-16C&productFormat=FGDB) | `cf5e1a785d5bf4fe99db935c2fbcb137b4328248d49351a9b48d78e7f8a919d0` |
| [T2-SE-16D](https://open.hkmapservice.gov.hk/OpenData/directDownload?productName=iB1000&sheetName=T2-SE-16D&productFormat=FGDB) | `4dd650a74bb96fd818f9661e55233f29240b626178961d75620786ba88e6c5ea` |
| [T2-SE-21A](https://open.hkmapservice.gov.hk/OpenData/directDownload?productName=iB1000&sheetName=T2-SE-21A&productFormat=FGDB) | `8c10f80c5d71ba89fcc3c95387c5096edbf9f83cd64b218936e94a265972d497` |
| [T2-SW-20B](https://open.hkmapservice.gov.hk/OpenData/directDownload?productName=iB1000&sheetName=T2-SW-20B&productFormat=FGDB) | `ea018204ad8dd14cdf058c806f0d70d7c5dbc7863b3e753ca6212798c645fbfa` |
| [T2-SW-20D](https://open.hkmapservice.gov.hk/OpenData/directDownload?productName=iB1000&sheetName=T2-SW-20D&productFormat=FGDB) | `d2a2c4cf15f8b2a721a43f8a5bd034ef920a790f15323934a8fb670840988868` |
| [T2-SW-25B](https://open.hkmapservice.gov.hk/OpenData/directDownload?productName=iB1000&sheetName=T2-SW-25B&productFormat=FGDB) | `a30768275ee128497ed2b6ec1fc44a5c555b3eab4deef29f23f41515ff0fe89b` |
| [T3-SW-23D](https://open.hkmapservice.gov.hk/OpenData/directDownload?productName=iB1000&sheetName=T3-SW-23D&productFormat=FGDB) | `9aa785d7a4d752707a86d2964055632ea387c5a622f9790aa84d7760bd1e5bde` |
| [T3-SW-24C](https://open.hkmapservice.gov.hk/OpenData/directDownload?productName=iB1000&sheetName=T3-SW-24C&productFormat=FGDB) | `586c6b39e87d71aac21c96eb973bbc5238e6c8013273b1da4172423ed306e2e5` |
| [T3-SW-7C](https://open.hkmapservice.gov.hk/OpenData/directDownload?productName=iB1000&sheetName=T3-SW-7C&productFormat=FGDB) | `cfefcc5209cfef95af18bcbd114862774e51fed698405c54b3ce4d50f23d3e8c` |
| [T6-NE-18B](https://open.hkmapservice.gov.hk/OpenData/directDownload?productName=iB1000&sheetName=T6-NE-18B&productFormat=FGDB) | `9cbe87c03622373225f404eae469be7381ad4729a8fece303bf1f192dc7802b4` |
| [T6-NW-16D](https://open.hkmapservice.gov.hk/OpenData/directDownload?productName=iB1000&sheetName=T6-NW-16D&productFormat=FGDB) | `101c70ce995e29a8f0a3bfda7ecf484876badda232233336890b1267b8e01de0` |
| [T7-NE-2A](https://open.hkmapservice.gov.hk/OpenData/directDownload?productName=iB1000&sheetName=T7-NE-2A&productFormat=FGDB) | `0f684d1f480697565efdd23f5552315fbc6e8b67fc5c6d8c2f45eb497968620d` |
| [T7-NW-3B](https://open.hkmapservice.gov.hk/OpenData/directDownload?productName=iB1000&sheetName=T7-NW-3B&productFormat=FGDB) | `6221bdd2915726d5792069a2818085295a5a0ab0bc45ae88ceb27ca33174eb93` |
| [T7-NW-3D](https://open.hkmapservice.gov.hk/OpenData/directDownload?productName=iB1000&sheetName=T7-NW-3D&productFormat=FGDB) | `d5241ebc19dcd734a6f3dde4ce324ec7a89765d1788d7a91e0a258c1722a7fb9` |
| [T7-NW-4A](https://open.hkmapservice.gov.hk/OpenData/directDownload?productName=iB1000&sheetName=T7-NW-4A&productFormat=FGDB) | `db34fdc17ba137ec681853ae18cbb5a1e14b7ad0cd407383128e03c78fd09f08` |
