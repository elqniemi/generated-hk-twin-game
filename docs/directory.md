# Building finder

Press **L** in the street or the Places menu. The list initially shows all nearby building parts in ascending straight-line distance. Type an English or Chinese building name, a shop, street address or numeric BuildingID. **Delete** clears the search. Use the wheel or arrow keys to browse. Click a result to inspect it. **Enter** goes inside and **Shift+Enter** goes outside. **Esc** returns to the current game without moving.

The north-up plan displays the selected part in yellow, its centre or the café doorway with a small dot, and the player in blue if nearby. The railway distance uses a station's reference entrance. It is not a walking distance. The map uses the same building polygons, water, parks and street lines as the 3D view. Street and footprint shapes can overlap at different heights.

```sh
./play --directory
./play --find "181-185 Gloucester Road" --directory
./play --find "Macchina"
./play --find "Starbucks" --directory
./play --find "Pacific Coffee"
./play --find "先施大廈" --floor 1 --room living
./play --find "Mikiki" --street
```

A building can have several parts. Every part in this version has an individual list entry. Use its **#** number for an exact match within the same data release. BuildingID is preferable when referring to the source product. The search tolerates differences in spacing, Latin case and punctuation. It also checks shop records and names observed inside buildings. Each result identifies one building part. A matching shop or alternate street address is shown on the second line. Search results distinguish a **mapped room** with a polygon from a **tenant** point, or a **shopfront** along the street. Among matching shops, a mapped room takes priority. A point or shopfront can be assigned a generated unit. A tenant name is not proof of current occupancy.

For a fitted [walk-in shop](retail.md), **Enter** goes into the aisle and **Shift+Enter** faces the store from the footway. Walk through the sliding doors, or press **E** to open them in manual mode. For grocery searches, the finder checks the nearest few matching street labels for a usable entrance. Explicit floor or room requests still use the building interior.

For other units, **Enter** opens the matching floor and looks into the shop from its doorway when there is a matching unit, unobstructed view and connection to the exit. Otherwise the game uses the floor entrance and tells you that the door was unavailable. **Shift+Enter** favours the recorded street frontage when available. Macchina has its own exterior door. For a test with 96 Starbucks records, 13 matches were room polygons, 72 were tenant points and 11 were frontages. The test checks the assigned name, actual opening and free floor at the destination.

At a building entrance reached with **Shift+Enter**, face the selected door and press **E** to enter that part. The finder remembers the selected destination within 1.55 m of the arrival point, including any shop and floor. This helps where two entrances overlap or a tower rises above a shared podium. Walk away or turn around to use ordinary doors. For a building with no accessible façade, **Visit from here** offers a transfer from nearby open ground. If only a station fallback can be found, use **Enter** in the finder.

## Where the records come from

Addresses are joined by public BuildingID from the Lands Department, Government of the Hong Kong Special Administrative Region, [Geo-Reference Database iG1000](https://data.gov.hk/en-data/dataset/hk-landsd-openmap-development-hkms-digital-g1k). The project uses the 20 November 2026 seamless FGDB release. Alternative addresses are retained. For example, 325–335 Jaffe Road and 181–185 Gloucester Road resolve to the same part. Site names are additional search aliases. Existing OSM and survey labels remain available. No address is assigned by snapping an unknown building to the closest house number.

The converted pack has 132,121 addresses on 129,116 parts. 2,785 parts have multiple addresses. The directory indexes 280,434 parts, including the surveyed and generated interiors, and adds a separate entrance for Macchina. It builds in memory when first opened. The primary table is the existing building pack, so coordinate and polygon data are not duplicated on disk.

The exterior search tests the building's exposed edges before looking farther away. Some towers have a wider podium, some entrances are inside a complex, and some parts do not meet the ground. The finder can use nearby clear ground as the exterior return position, or a nearby station entrance if all local candidates are obstructed. It does not claim that every façade is directly accessible. A generated plan is a visual approximation. Buildings are not navigation or accessibility surveys.

## Rebuild and check

```sh
python tools/addresses.py
python tools/letters.py
cmake --build build --target harbour_directory
ctest --test-dir build -R '^directory$' --output-on-failure
build/harbour_directory --world
```

Use `python tools/addresses.py --cache` to reuse an extracted dataset under `raw/address/full`. The C++ check verifies every row against the owning tile and ordinal, English and Chinese search, alternative addresses, shop search and round trips through 240 sampled interiors. See [interiors](interiors.md) for the exhaustive floor checks, which test a separate stage of the generator.

The optional `--world` audit covers all 280,434 parts with their adjacent building tiles, paving and waterfront surfaces. With seed 852, 274,407 arrival points were by the façade, a further 5,993 were on nearby ground and 34 required a station fallback. Without an explicit selection the nearest-door rule picked the intended part directly at 257,926 points. The audit checks the generated indoor spawn, the exit interaction and exact return position. For station fallbacks the test uses the station reference as a return position. Actual station approaches are tested by `harbour_arrivals`. These counts describe the simulation. They do not establish that a real public street entrance exists for each part.
