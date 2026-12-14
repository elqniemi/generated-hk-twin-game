# Hong Kong street façades

## Integration

Build the game and the `harbour_facade` and `harbour_facade_districts` tests against `src/facade.hpp`. The shell and close fittings use the same quality setting. Interior courtyard views share the residential wall material through `frontage::shellWindows(type)` and `frontage::flatOrigin(type)`.

Ship `data/facade.glsl` with the renderer. It uses the existing windows sampler, sky, seed and daylight uniforms. The shop displays and entrance doors use the shared `Mesh::pane` pass and material 47. All other artwork comes from the existing window, shop, poster, lettering and material atlases. There are no new packs, texture units or build dependencies.

Keep `data/facade_edges.hk` and `data/facade_types.hk` in packaged builds. Both are optional at runtime. Without them the original nine broad shop categories still work, but coincident podium and tower fronts can overlap and some trades get generic interiors.

## Neighbourhoods

`src/facade_districts.hpp` gives 65 local centres a choice of 27 palettes. Each centre uses the game's east and south coordinates in metres. A building's footprint and ID place it in a neighbourhood. A small, stable offset mixes nearby styles at the edges. The world seed changes the paint, frames and fittings within that neighbourhood. These are illustrative designs. The measured footprints, roof elevations, photographed landmarks and mapped shop names stay in place.

- Western District mixes jade, coral and ochre walls. Wan Chai favours tiled piers and canvas shades. Central has cooler glass and folded fins, while hillside apartments favour projecting balconies.
- Mong Kok and Prince Edward have dense, double-sided signs with individual character panels, tube outlines and braced supports. Shop names and measured tenant positions come from the usual layout. The extra depth and height are included in station and bus-stop clearance checks.
- A long projecting sign can overhang the kerb. The generator samples the terrain below both edges of the tray and raises the brackets to clear double-deckers and trams. A low roof limits the sign to a 2.42 m projection over the pavement.
- Sham Shui Po, Kwun Tong and Kwai Chung favour continuous window bands. `src/facade_workplaces.hpp` adds factory shutters, stair cores and sheltered school corridors to larger buildings in the utility class. Small sheds keep simple walls.
- New towns, village houses and outlying islands use their own colour combinations. Selected unsurveyed roof pads carry tilted solar panels, screened equipment or planted terraces. Surveyed rooftop fixtures retain priority.

Close residential walls can have one or two groups of projecting bays above the shop signs. Wall grids, individual casements and upper stacks share the same room coordinates. The economical path omits those extra projections. At skyline distance the simplified ring uses the same paint as the street block. Material 45 carries an explicit glazing type so blue apartment blocks and bronze offices retain their respective window patterns.

## Placement and detail

- `retail::run(f, i, edge, architecture)` reserves a return at convex shop corners. `retail::layout(f, i, run, architecture)` returns ordered slots on an edge where `edge.shop` is true. The centre of a slot is `run.b + run.r * slot.x`. Its `kind`, `name`, `w`, `id` and `project` fields are independent of detail level and tile order.
- Mapped observations take precedence over generated tenants. The layout assigns them in projected order, merges monolingual aliases, splits unambiguous single-field Chinese and English pairs and favours bilingual observations on crowded edges. Long names fit the sign. Chinese blades use complete glyphs from the shared font. A small name-based heuristic gives selected upscale malls broader, stone-clad bays and suppresses street blades. It only changes the trade mix of unmapped spaces.
- The default registration at seed 852 anchors bay widths on mapped rows and preserves their corner returns when an adjacent wall is procedural. This fixes a seed-dependent loss of a narrow tenant. Varying the world seed still changes fittings, window occupancy, paint and procedural shops. At seeds 0, 852, 982675 and 4294967295, the mapped rows now match the original seed 852 registration byte for byte.
- One seeded profile per elevation sets the opening width, storey rhythm and spandrel depth. The renderer estimates a plausible storey count if the supplied count conflicts with the measured height. Close bays have projecting cheeks, sills, sliding frames, fanlights, grilles, curtain and blind inserts, compressor brackets, pipes and drying rails. Projecting stacks continue above the individually fitted storeys. The middle distance keeps the AC bodies and silhouettes with fewer fittings. Distant and economical apartment walls use one aligned quad per elevation.
- A service run follows the first floor of older buildings. The cables sag between brackets on masonry piers, below the compressor shelves and above the fascia. Drying rails project further in front of windows with a fanlight compressor. Drainpipes stop at a clear floor band above high stair roofs.
- Recessed shops wrap the atlas image over the back, floor, ceiling and two returns. Shelves, trays, glass counters, garments, phone stands, menus and furniture are separate geometry. The lettering sits on a framed sign tray. Projecting signs have backplates and brackets, fit below the roof and favour the nearest suitable pier within the tenant's frontage. Old residential entrances can have a glazed vestibule, intercom, mailboxes, a service window and a shuttered vent.
- Specific name cues distinguish noodle counters, local cafés, coffee shops and takeaway counters. Ambiguous restaurant names get a dining room without a specific menu. Laundry machines, reception desks and teller screens use the same fitting system. Soft contact shadows use the existing transparent shadow material and stay within the shop floor.
- Business names in empty slots, stock, prices, opening state, window occupants, fittings, material ageing and lighting are illustrative. Placement inherits the street-edge assignment from the building pack. Indoor businesses may occupy another floor in reality. A shop recess is a street display independent of the walkable interior plans. The building solids and retail observations are unchanged.

## Transit clearance

The first frontage query builds a spatial index from the same measured public thresholds and access links used by the station renderer. It reserves the stair or walkway, landing and forecourt, including height, before the corresponding station tile has to be visible. The stop flags reserve a conservative envelope for a pole, bench or shelter because the street renderer chooses orientation from nearby roads. Ground-level covered approaches and stair or escalator segments come from the existing public passages pack. No pointers to streamed meshes are retained.

A shop next to a protected approach keeps its displays inside the façade. Canopies, projecting signs, projecting gallery trim and return cabinets are omitted where they could intrude. Where an opening intersects a shop, the display uses the longest remaining interval **within its original slot**. If less than 2.4 metres remain beside a station opening, only the inset label and flush infill are built. The existing station opening mask cuts the actual passage.

An independent public stair has no station mask. The frontage leaves its opening clear, suppressing the fictional tenant where necessary and retaining a mapped name on the fascia. If the stair would hit the standard shop backing, a deeper recess follows the flight towards the measured landing. The recess ends at a glazed entrance and has a maximum depth of 6.3 metres. This is a visual connection. The project still uses its existing walkable paths and collisions. A canopy can occlude a sign. Steep grades, acute corners, overlapping source solids and conflicting rail or canopy geometry can still cause local clipping.

## Glass shader

The full renderer loads `data/facade.glsl` after the shared shader definitions and before `world.frag`. Materials 21 and 23 share the existing call.

```glsl
facadeGlass(windows,M,uv,P,n,v,dist,albedo,emit,rough);
```

Material 21 uses the 4 × 4 window atlas. On residential shells, the integer U offset starts at `64 + 128 * skin`. Each module spans a quarter repeat. The 128-repeat range leaves room for the wall phase and up to 160 bays. The full shader removes this offset before choosing window crops, occupants and lighting. The incoming emission encodes the opening, spandrel and age in thousandths. The shader replaces it with the actual light contribution. Individual panes and equipment use their usual atlas coordinates.

Material 23 carries the spandrel fraction in the same field on tower walls. Panel angles perturb the reflected street slightly. Blinds, partitions and ceiling lights follow a suite grid. Reflections within 295 metres use a world-space proxy for the opposite street, so a particular opposite building may differ from its reflection. Quality zero keeps the separate lightweight material path. The integer atlas offset preserves the repeat in that path.

## Data and checks

The two optional indices are already included. Rebuild them only when their inputs change. Run from the project root using the existing extracted data and Python environment. The edge builder needs NumPy and Shapely 2.1. The trade builder only uses the Python standard library. Neither changes the building pack.

```sh
PYTHONPATH=tools .venv/bin/python tools/facade_types.py
PYTHONPATH=tools .venv/bin/python tools/facade_edges.py
```

The trade index stores a length-salted 32-bit FNV-1a key and one category byte for each unambiguous override in `raw/shops.pickle`. Generation checks for collisions. The edge file derives from `data/blocks.hk`. It clips a shorter, nearly coincident wall to the top of the owning solid and transfers shop observations with corrected coordinates. This snapshot contains 5,905 trade entries, 2,282 coincidence records and 92 transferred labels. The files total 55,502 bytes.

```sh
g++ -std=c++17 -O1 -Isrc -Ithird_party tests/facade.cpp src/images.cpp -lglfw -lGLEW -lGL -lSDL2 -o raw/facade-check
raw/facade-check --scan
```

The standalone checks exercise every shop class, ordinary and restricted display bounds, seed restoration, sign and AC mounting across detail changes, cable clearance, roof and lintel clearance, window grid alignment, atlas boundaries, valid mesh indices, corner clearances and an Alexandra House overlap. The optional scan verifies the transit index against active doorways, public flights and stop flags. It checks all street rows for valid widths, contiguous coverage, unique sign text and glyph availability. It builds each mapped shop against restricted depth bounds, compares its registration at two seeds and checks the public stair beside Causeway Bay exit B.

At seed 852 the scan finds 280,434 building records, 2,281 applicable shared edges, 90,634 retail rows, 202,025 slots and 10,266 mapped shop labels. The transit checks cover 639 portals, 4,656 public flight segments and 10,840 stop flags. Of 652 slots that intersect a public entry, 300 retain space for a narrower display. These counts refer to the current data snapshot.

The district tests check seeded variation, projecting wings, sign and roof bounds, gallery and factory fittings, and the shared landing at Sai Ying Pun exit C. The optional scan compares 24,573 simplified skyline outlines with their corresponding street buildings. It also checks the actual overhanging meshes against terrain. At the default seed 25,668 shop rows have signs projecting beyond 2.42 m, with at least 4.9 m of clearance above ground. This measures terrain height and does not model elevated roads.

```sh
cmake --build build --target harbour_facade_districts harbour_facade
build/harbour_facade_districts --scan
build/harbour_facade --scan
```

The project uses the [Geofabrik Hong Kong extract](https://download.geofabrik.de/asia/china/hong-kong.html) dated 12 December 2026, © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright) under ODbL, and building data from the Hong Kong Lands Department via [CSDI](https://portal.csdi.gov.hk/). See [source credits and terms](sources.md), [station entrances](entrances.md) and [street data](streets.md) for the shared inputs, attribution and redistribution terms. This pass introduces no third-party inputs.

## Native captures

Use the current executable in place of `raw/facade` if needed. The first three views show the same Mong Kok café and jeweller from the front and from opposite ends of the pavement. Watch the sign brackets, counter returns and tabletop against the interior as the viewpoint changes. High-quality stills use four jittered samples. Pass `--samples 1` for a quick check.

```sh
export SDL_AUDIODRIVER=dummy
xvfb-run -a raw/facade --mute --no-hud --quality 2 --weather 1 --ground 543 -141 1.53 .29 --capture shots/facade-day.png
xvfb-run -a raw/facade --mute --no-hud --quality 2 --weather 1 --ground 542 -146 2.45 .147 --capture shots/facade-south.png
xvfb-run -a raw/facade --mute --no-hud --quality 2 --weather 1 --ground 543.95 -137 .687 .124 --capture shots/facade-north.png
xvfb-run -a raw/facade --mute --no-hud --quality 2 --weather 2 --ground 542 -146 2.45 .147 --capture shots/facade-rain.png
xvfb-run -a raw/facade --mute --no-hud --quality 2 --weather 2 --ground 549.8 -104 3 .089 --capture shots/facade-night.png
xvfb-run -a raw/facade --mute --no-hud --quality 2 --weather 1 --ground -215 -1407 1.74 .29 --capture shots/facade-sham.png
xvfb-run -a raw/facade --mute --no-hud --quality 2 --weather 1 --ground -541.97 4143.65 -2.546 .16 --capture shots/facade-princes.png
xvfb-run -a raw/facade --mute --no-hud --quality 2 --weather 1 --ground 459.312 -529.08 1.073 .149 --capture shots/facade-prince-edward.png
xvfb-run -a raw/facade --mute --no-hud --quality 2 --weather 1 --station CAB --street --capture shots/facade-causeway-bay.png
xvfb-run -a raw/facade --mute --no-hud --quality 2 --weather 1 --ground 1883.65 4308.2 -.375 .087 --capture shots/facade-stair.png
xvfb-run -a raw/facade --mute --no-hud --quality 2 --weather 2 --ground 544 -143 2.95 .173 --fov 63 --capture shots/facade-mong-kok.png
xvfb-run -a raw/facade --mute --no-hud --quality 2 --weather 1 --ground 549.8 -104 3 .18 --fov 65 --size 1360 816 --samples 3 --seed 852 --capture shots/facade-mong-kok-day.png
xvfb-run -a raw/facade --mute --no-hud --quality 2 --weather 1 --at -2264 92.41 3489 -3.1 -.237 --fov 56 --capture shots/facade-sai-ying-pun.png
xvfb-run -a raw/facade --mute --no-hud --quality 2 --weather 1 --at 5192.16 5.61 339.22 .776111 .324 --fov 64 --capture shots/facade-kwun-tong.png
xvfb-run -a raw/facade --mute --no-hud --quality 0 --weather 1 --ground 549.8 -104 3 .089 --capture shots/facade-fast.png
xvfb-run -a raw/facade --mute --no-hud --quality 2 --weather 1 --ground 549.8 -104 3 .089 --size 960 600 --benchmark 18
xvfb-run -a raw/facade --mute --no-hud --quality 0 --weather 1 --ground 549.8 -104 3 .089 --size 960 600 --benchmark 18
xvfb-run -a raw/facade --mute --no-hud --quality 1 --weather 1 --ground 544 -143 2.95 .147 --size 960 600 --benchmark-walk 60
```

Two independent 1360 × 816 daytime Mong Kok captures at seed 852 were byte-identical. Seed 982675 changed the paint, fixtures and projecting signs while keeping the observed tenants in place. The default seed used 392,955 triangles at High and 53,885 on the economical path for this camera. Both runs reported zero GL errors.

### Earlier shop fitting benchmark

With the rest of the renderer held fixed, the High view in Mong Kok changed from 384,164 triangles and 479 draws to 384,797 triangles and 478 draws. The economical view changed from 52,744 to 52,512 triangles. The walking run started with 308,873 triangles, up from 301,751, and reached the same position in both runs. All six runs reported zero GL errors. Two independent 1600 × 1000 four-sample captures of the first view were byte-identical.

These are short tests on Mesa llvmpipe with a 960 × 600 window and five worker threads. In the final run the revised scene averaged 2.87 fps at High, 23.67 fps on the economical path at 556 × 348 and 4.05 fps while walking at 806 × 503. Software timings vary with system load. Checking the 30 fps target requires a hardware GPU.
