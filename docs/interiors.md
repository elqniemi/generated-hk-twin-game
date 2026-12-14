# Building interiors

## Exploring on foot

At an illuminated [walk-in street shop](retail.md), approach the glass and walk through. In manual mode use **E** or **Use** first. The rear lobby leads to this building interior. In malls, markets share the street shops’ individual product artwork, shelf stock and chilled cases.

Face a loaded building edge from within 3.45 m and press **E**. A footbridge or deck can enter above ground. The approach must be outside the footprint and near its vertical extent. Flight, underground street travel, stations and trains use their own controls.

| Control | Action |
|---|---|
| WASD, Shift, C or left Ctrl, Space | Walk, run, crouch or jump |
| E at a lift | Advance to the next floor, wrapping at the top |
| E at a named tower stop | Enter that tower above the podium |
| E at a stair marker | Ascend from the front or descend from behind. The top and bottom have one destination. |
| Page Up / Page Down | Change floor anywhere, within the current building’s limits |
| G | Follow an exit route from the current position |
| E at the exit, or R anywhere indoors | Return to the original street or deck position, facing out |

A lift arrival favours the same core on the destination floor when one is available. Coming down from a tower returns to the highest available podium floor. The exit and lift buttons check the intervening walls. Changing floors, including at a mapped stair or escalator, is an instant transfer. There is no continuous stair animation.

The following street poses work with the game’s `--ground` option. Add `--floor N` to enter directly, using 0 for G/F and a negative number for a basement. Without that option, press E at the façade.

| Place | Arguments | What to look for |
|---|---|---|
| Mikiki | `--ground 3406.1426 -1662.5394 -2.0074 0` | G/F shop bays, tower transfers and 1/F |
| Dragon Centre | `--ground -462.1935 -1384.6583 -2.4466 0` | 8/F food court and Curry Corner |
| Temple Mall South | `--ground 3041.2012 -2492.8489 -1.5977 0` | G/F and B1 |
| Central Government Offices | `--ground 56.1039 4277.0840 -1.3188 0` | 3/F workspaces, meeting rooms and window views |
| Sincere House | `--ground 631.5806 -114.0911 -1.7624 0` | 1/F studios, connected rooms and a lift lobby |
| Mong Kok New Town Mall | `--ground 492.0869 -120.7927 1.3824 0` | G/F retail |
| Regal Kowloon Hotel | `--ground 1399.7473 2247.7988 -0.7279 0` | G/F reception and shops, lift from 3/F into the 4/F tower |

## How a floor is built

The optional `data/indoor.hk` pack associates records with a tile, building-part ID and footprint anchor. See [public indoor surveys](venues.md) for the versioned snapshot, exact rebuild instructions and provenance. The reader also works without this pack. Rebuilding the C++ code needs no map conversion or additional shader.

The [Lands Department 3D Indoor Map](https://data.gov.hk/en-data/dataset/hk-landsd-openmap-3d-indoor-map) comes from the Lands Department, Government of the Hong Kong Special Administrative Region, via DATA.GOV.HK. The merged data also includes © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright), ODbL 1.0. Keep the [source credits and licence notices](sources.md) with the game and derived data. Interiors reuse the existing offline city, character, shop, poster and glyph assets.

* The planner reads surveyed rooms, doors, walls, circulation, tenant points and level outlines before filling unassigned areas. Partial level outlines cannot hide measured rooms. A point may identify a tenant without defining its boundary. The simulation preserves surveyed polygons and names, even when the displayed sign has to omit an unsupported line. Existing station geometry stays separate.
* Building, floor, feature and fixture identifiers combine with the game seed to select generated details. The approach affects the arrival side. The same seed and source data reproduce the fit-out. A mixed-use building may have shops below flats or offices. A matching upper part can extend a podium lift. Separately named, directly supported towers can have dedicated stops on G/F. The supported parts must be present in the loaded city.
* Generated flats may join adjacent bays behind one entrance, with internal doors connecting living spaces to bedrooms, kitchens or washrooms. Independent studios fit a bed and galley where possible. Hotels have guest rooms, twin or double beds, luggage and en-suites where there is enough depth. Larger offices have workstations, meeting rooms, private offices and staff lounges.
* Shop names and trade hints can select a branch counter, salon, laundry, bookshop, bakery, café or food service. Dining booths, display cases, stock, menus, prices, screens, visitors and furniture are simulated. The game makes no claim that these details, generated room uses, addresses or missing connections have been surveyed.
* Oriented collision boxes protect doorways, fixtures and walls. A connectivity pass cuts through blocked partitions and clears obstructing fittings. A reverse search from the exit supplies turn hints. A larger grid and swept edge checks help retain narrow doorways on large mapped floors. Very small footprints may have no freestanding furniture or separate lift stop. Floor keys and immediate departure remain available.
* A floor keeps its own shell, visibility data and nearby 9 m furniture cells. Close models add joinery, fittings, material detail, local lights and visitors. Quality zero uses shorter ranges, fewer lights and simplified glazing. Upper-floor views use the city terrain, street surfaces, nearby building shells, vegetation, water and skyline. Exterior detail is simplified and loaded on demand through visible openings.

## Verification

Run the independent executable from the repository root. It does not write any source data.

```sh
mkdir -p raw/interiors-test shots
g++ -std=c++17 -O2 -Isrc -Ithird_party tests/interiors.cpp src/images.cpp \
  -lglfw -lGLEW -lGL -lSDL2 -o raw/interiors-test/test
raw/interiors-test/test --mapped --audit --hotels --world
SDL_AUDIODRIVER=dummy xvfb-run -a raw/interiors-test/test --capture --benchmark 12
```

The default run tests entry from all four sides of a low-detail tile, height and facing limits, collision, wall-separated prompts, street and deck return positions, lift and stair transfers, individual tower destinations, private rooms, shop fixtures, seed changes and the pack-free fallback. Seven real street approaches exercise ten floors. The optional checks cover the following cases.

| Option | Checks |
|---|---|
| `--mapped` | All floors containing surveyed rooms, including original IDs, names, polygon vertices, door positions, reachable approaches and lift routes in both directions |
| `--audit` | Independent flood on sampled ground floors, skipping very large footprints in the fine flood |
| `--hotels` | Upper levels of named or substantial hotel parts, beds, complete three-fixture en-suites and door connectivity |
| `--world` | Every ground-floor part, usable exit spawns and both directions of every generated primary lift route |
| `--capture` | Room, shop, lobby and hotel screenshots in `shots/interiors-*.png`, plus a moving route through Mikiki |
| `--benchmark N` | N warmed, GL-complete frames per view at quality 0 and 2, with geometry, cache and GL error checks |

### Checked snapshot

The run with the 6,256,498-byte indoor pack (SHA-256 prefix `d7616ff98b5c3ddf`) retained 23,146 polygons across 5,465 mapped floors. The street-entry tests checked 708 room approaches and seven round trips into towers above Mikiki. An independent flood checked 10,851 approaches in a sample of 1,992 ground floors with no failures. The hotel pass found beds in 96,269 bedrooms and all three fixtures in 58,828 connected en-suites across 6,447 upper floors.

The full block sweep found valid exit spawns on all 280,434 ground-floor parts. It checked the routes in both directions for 173,212 primary lifts. Of 173,417 multi-storey parts, 205 had no separate landing. The sweep counted 1,155 parts with no freestanding furniture. These counts describe the simulation with the supplied data and default seed.

The block sweep starts inside each part. A valid spawn does not prove that the outside walking network can reach every footprint. Large sites can pause on first entry while their floor connectivity and scenery are built. The independent rendering benchmark excludes floor generation, the HUD and external simulation.
