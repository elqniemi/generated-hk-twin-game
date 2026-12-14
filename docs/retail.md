# Walk-in street shops

Choose **7-Eleven · Mong Kok** in the launcher and walk straight ahead. The shop is on the other side of the glass, a few steps from the start. Walk past the baskets and checkout to the chillers, turn around and follow the green **Exit** sign out to the pavement. The street stays live while you shop.

| Control | Action |
|---|---|
| **Doors Auto** in Settings | Approach either side of the glass to open it. This is the default. |
| **Doors Use** in Settings | Face a nearby entrance and press **E** or tap **Use** to open or close it. Step clear of the track before closing. |
| **E** at the rear lobby door | Enter the building interior. Leaving the lobby returns you to the shop. |
| **R** in a street shop | Return directly to the pavement outside its entrance. |
| **L** in the street | Open the [building finder](directory.md). Try `7-Eleven`, `PARKnSHOP` or `Wellcome`. **Enter** visits a matching shop. **Shift+Enter** puts you outside. |

## Try a walk

In the browser use `?place=seven&weather=5&walk` for the rainy approach or add `&doors=use` for manual doors. `?find=PARKnSHOP` opens the finder. Multiple locations may share the same name.

For native builds run from the project root. The camera angles are in radians. The first example starts on the pavement, the second is in the aisle.

```sh
./play --place seven --weather 5 --walk --manual-doors
./play --place seven --weather 5 --enter
```

These positions face actual street labels in the supplied map with the default seed. Start 3.1 m from the door and walk forward. The small roadside store and the crane arcade both fit between two narrow party walls.

| Location | Native launch options |
|---|---|
| PARKnSHOP | `--at 308.66653 3.87984 1255.63403 1.80933 .12` |
| Wellcome | `--at 468.92413 4.16669 420.03110 -.18379 .12` |
| Yiu Fung Store | `--at -1151.88025 8.36770 3792.65503 -2.40286 .12` |
| G1 Catch | `--at 554.14264 5.28669 -94.57848 1.38258 .12` |
| Dr Plant | `--at 555.72308 5.28294 -86.2411 1.38260 .12` |
| Mirabell | `--at 511.73163 5.00930 -7.61954 1.38109 .12` |

## What the simulation knows

The survey supplies building outlines and some observed shop labels. The engine fills gaps in the retail rows with generated businesses. It infers the floor plan, merchandise, prices, staff, lighting and fittings. These are illustrative, and the survey can contain older businesses or names from another floor. You can walk the aisles and use the doors. The checkout and arcade machines are scenery.

The Hong Kong 7-Eleven interiors have white acrylic fascias, orange door surrounds and fluorescent lamps above the sliding doors. Wider counters fit a steamer, microwave, cups, printer and a dual display. The clerk scans a packet and keys in the price. Each display faces its intended viewer.

A walk-in shop needs enough room for a traversable aisle, working doors and a safe approach. The planner tests concave walls, neighbours, public passages and station openings. It checks the accepted street furniture, pedestrian barriers, traffic and pavement height across the approach. At a tight corner it can fit narrow solid returns or move the door within the existing bay while preserving the original sign position. Where a walk-in room cannot fit, the street keeps the normal display. An upper floor or a building without a fitted street room still uses the [building interior](interiors.md) route.

Each shop retains a stable identity across the moving tile window. Depending on quality, the engine keeps two, four, six or eight nearby rooms active. Selection uses the player's position and keeps an occupied room. Looking around does not reset a moving door. A distant or unselected bay uses the lightweight façade. Nearer rooms switch between three levels of stock detail. The highest adds shaped bottles, foil bags, tapered instant-noodle cups, shoe profiles and other individual goods. The full city remains visible through the glazing. The renderer can skip drawing it when the whole shop opening falls outside the camera frustum.

## Reproduction

Build the CPU test and run it from the project root. The optional world sweep checks space allocation before street clearance. The grocery replay fits the mapped branches against their actual street tiles and walks through each selected entrance in both directions. Counts are fitted bays and may include more than one observation of a business.

```sh
cmake --build build --target harbour_retail
ctest --test-dir build -R '^retail$' --output-on-failure
build/harbour_retail --world
build/harbour_retail --grocers
```

The packaged atlas in `data/packaging.jpg` contains 55 product designs and 11 notices. Run `python3 tools/product_labels.py` with Pillow, Lato and Noto CJK to reproduce the artwork. Both street rooms and indoor markets use these labels on physical fixtures.
