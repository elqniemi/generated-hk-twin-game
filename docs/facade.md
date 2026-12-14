# Hong Kong street façades

## Integration

Build the game and the `harbour_facade` and `harbour_facade_districts` tests against `src/facade.hpp`. The shell and close fittings use the same quality setting. Interior courtyard views share the residential wall material through `frontage::shellWindows(type)` and `frontage::flatOrigin(type)`.

Ship `data/facade.glsl` with the renderer. It uses the existing windows sampler, sky, seed and daylight uniforms. The shop displays and entrance doors use the shared `Mesh::pane` pass and material 47. All other artwork comes from the existing window, shop, poster, lettering and material atlases. The window improvements reuse the existing texture units. The shared clearance checks require `data/scenery.hk`.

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

## Service lanes and closed shops

[The wall fittings](../src/facade_lane.hpp) use the existing building seed, material atlas and Traditional Chinese lettering. In the closest detail band, a clear rear wall 1.90–3.19 m wide can carry a slotted postbox grille, a water meter hatch, a louvre or an enamel inlet cover. A wider service bay can have a noticeboard between the door and meter. Handbills, tape and hanging cables are separate geometry. On some closed shutters, the lettering or brush strokes follow the tilt and gaps of the folded steel slats.

The [placement checks](../src/facade_utility.hpp) reserve station approaches, shop apertures and adjoining walls. If an obstruction clips a long wall, the generator can fit a smaller assembly on one clear section. The bottom rail follows the low side of the pavement. The generator skips steep steps, shared walls and temporary sheds. The new fittings stay within the existing pedestrian clearance, add no lights and disappear with their local wall detail. Fast omits the compact service assemblies. All fittings, notices and painted marks are illustrative.

The metalwork draws on the slotted gate and tiled pier at [7–9 Reclamation Street](https://www.oneday.com.hk/en_US/buildings/7-9-reclamation-street/), a [Mong Kok entrance](https://waterforfree.org/fountain/9629/) and [Hong Kong roller shutters](https://www.scmp.com/business/article/3200104/street-level-shops-offices-and-industrial-property-bear-brunt-hong-kongs-stuttering-economy). The cabinet lettering follows the [Hong Kong Fire Services Department’s bilingual wording](https://www.hkfsd.gov.hk/eng/source/circular/2021_09_eng_20211130_162156.pdf#page=5). The game uses original geometry and artwork. No reference photograph is shipped with these fittings.

For a walking-height check, use `--seed 852 --quality 2 --weather 5 --time 68.38 --fov 66` and one of these views.

| View | Ground pose |
| --- | --- |
| Mong Kok, wires and enamel panels | `--ground 594.2388 -14.082 1.3721 -.132` |
| Mong Kok, folded metal shutter | `--ground 573.7143 -62.7892 -.183032 -.024` |
| West of Nathan Road, service court | `--ground 434.1644 -170.3722 -.181599 -.012` |
| Tsim Sha Tsui, side lane opposite shops | `--ground 699.7541 2403.6477 2.891 -.012` |

## Cantilevered neon

In Mong Kok and Prince Edward, [the sign generator](../src/shop_neon.hpp) mixes tall enamel blades with Chinese lettering, bilingual fluorescent boxes, slender tube borders and projecting round end boxes. A pharmacy can have a glass cross, a jeweller a diamond and a noodle shop a steaming bowl. Both sides read in the direction of the approaching viewer. A circular end box stays on the road end of the truss from either direction. The generator preserves mapped shop names and their fascia colours. The designs, bracket heights and placement of individual tubes are inferred.

A pair of steel trusses supports the case. Close views include anchor plates, fasteners, tension stays and a sagging electrical feed. The solver reserves a 390 mm wide corridor up to 6.74 m deep. Beyond the ordinary 4.28 m bracket it checks terrain along both edges at 410 mm intervals, then clips against adjacent buildings, traffic, elevated paths and street fixtures. Where a long bracket will not fit, the generator can shorten the sign, retain a pavement blade or omit the projecting hardware. Stair and station forecourts keep priority.

[Material 107](../data/shaders/harbour_signs.glsl) shares the existing lettering atlas between the full and economical renderers. It filters the stroke coverage, glass core, rows of lamps and panel seams before glare and tone mapping. One light per double-sided case contributes to direct illumination and the street irradiance volume. Near and distant signs use the same letter positions, colours and light. The text layout is computed once for both faces, including the letter shadows. Even the cylindrical shells use the shared quad index buffer.

## Street-level streaming

[The shell generator](../src/facade.hpp) records the fitted wall style, footprint bounds and one byte per edge in the nearest tiles. The street pass rejects distant footprints first, then checks the exact distance to each candidate wall. It builds a full edge only when the detail level or walk-in shop opening actually needs a new mesh. This keeps the original tile and parcel order, opening swaps and clearance tests. Changing the seed or quality discards the tiles and their classifications together.

[The street pass](../src/city.hpp) stages each upload in a shared CPU mesh. Its retained capacity is limited to 512 KiB at Fast and Balanced or 2 MiB at High and Ultra. Each wall owns its GPU buffers, visibility bounds and lights. A bilingual projecting sign measures its two lines once and uses the same advances for the letters and shadows on both sides.

### Mong Kok streaming measurements

A native replay sampled 224 ground-level camera positions over 452 m. It called `City::update` until the local streaming budget was clear at each position. The route began at Nathan Road, passed the 7-Eleven and returned along the market street. The two builds used the same mapped packs, Clang 19 at `-O2` and Mesa llvmpipe. Startup and image rendering were excluded. Timed runs measured CPU time on the calling thread, including wall uploads. Fast used visibility packets. The values below are medians over eight forward passes at Ultra and six at Fast, with the build order reversed halfway through.

| Setting | Façade CPU time per route | Allocation calls | Cumulative bytes requested | Full edge builds in the street pass |
| --- | ---: | ---: | ---: | ---: |
| Ultra, before | 346.8 ms | 277,126 | 329.05 MiB | 191,172 |
| Ultra, after | 216.8 ms | 142,799 | 4.94 MiB | 1,708 |
| Fast, before | 119.8 ms | 84,620 | 105.21 MiB | 12,843 |
| Fast, after | 71.7 ms | 41,100 | 30.96 MiB | 676 |

The byte counts sum requests to C++ `operator new` during the façade pass. They measure allocation traffic. On the Ultra route, staging capacity peaked at 1.40 MiB and the tile classification vectors at 62.4 KiB. Frame rate also depends on the renderer and device.

To repeat the camera path, interpolate the following east and south coordinates in metres. Take 52, 34, 68, 29 and 41 positions on successive segments, including the start and excluding the end. Use `db.floorPoint(p, 1.6f)` and prime the first position with a full update.

```text
447.160  -326.920
467.650  -221.350
480.903  -153.931
508.377   -19.789
565.400   -29.000
549.310  -110.270
```

A separate replay compared hashes of the vertices, indices, transparent elements, instances and lights of every generated façade, together with the building, edge and detail level. Both directions matched on the default seed and seed 3941. On Ultra the forward pass generated 1,708 walls, 2,573,037 vertices, 4,193,619 indices, 291,577 instances and 5,013 lights in both builds. The `mesh_upload_gl` regression also reuses one builder across two clusters and then retires a wall, checking for stale lights, bounds and draw counts.

## Transit clearance

The first frontage query builds a spatial index from the same measured public thresholds and access links used by the station renderer. It reserves the stair or walkway, landing and forecourt, including height, before the corresponding station tile has to be visible. The stop flags reserve a conservative envelope for a pole, bench or shelter because the street renderer chooses orientation from nearby roads. Ground-level covered approaches and stair or escalator segments come from the existing public passages pack. No pointers to streamed meshes are retained.

A shop next to a protected approach keeps its displays inside the façade. Canopies, projecting signs, projecting gallery trim and return cabinets are omitted where they could intrude. Where an opening intersects a shop, the display uses the longest remaining interval **within its original slot**. If less than 2.4 metres remain beside a station opening, only the inset label and flush infill are built. The existing station opening mask cuts the actual passage.

An independent public stair has no station mask. The frontage leaves its opening clear, suppressing the fictional tenant where necessary and retaining a mapped name on the fascia. If the stair would hit the standard shop backing, a deeper recess follows the flight towards the measured landing. The recess ends at a glazed entrance and has a maximum depth of 6.3 metres. This is a visual connection. The project still uses its existing walkable paths and collisions. A canopy can occlude a sign. Steep grades, acute corners, overlapping source solids and conflicting rail or canopy geometry can still cause local clipping.

## Window lighting and detail levels

The full renderer includes [facade.glsl](../data/facade.glsl) before the world shader. Its residential material uses a quarter of the 4 × 4 window atlas per bay. The integer U offset starts at `64 + 128 * skin`. Each elevation has a stable grid, with room addresses counted down from the roof. Both the individual sashes and the one-quad wall refer to these addresses. Changing the camera distance preserves the apartment and office light circuits. Upper stacks use a shallow parallax recess, drawn blinds and distinct cladding. Older casements retain more of their photographed fittings. Modern bays show more of the reflected sky and neighbouring windows, with an estimated street depth where the single wall carries no survey probe. The shader blends rails and thin glazing bars into their covered area as the image recedes.

At walking distance each fitted opening is one optical surface behind real frames and hinges. A negative emission tag on material 21 holds width and height in decimetres and a vintage flag. The shader traces the view ray to a floor, ceiling, side or back wall and clips the curtains, furniture, practical lamps and shelves to that room. It adds light from within the apartment to the HDR pass independently of direct sun. The geometry can include a recessed balcony with a glazed guard, a folding shade, a laundry frame or a planter with leaves from the shared foliage atlas. Fast mode samples a single crop per opening.

Nearby windows use a [horizontal ray through survey outlines](../src/facade_probe.hpp) to estimate the distance and cornice of the opposite wall. Openings, colours and reflected signs on that wall are inferred. Some reflections will differ from the actual opposite building. At 172–285 m this proxy fades into the atmospheric reflection.

On material 23 the office grid records the curtain-wall profile and roof registration. Each wing chooses one of 16 vertical offsets, each containing the five screen profiles in 128-storey ranges. This keeps aligned structural ribs on separate elevations from repeating the same room lighting. At short range folded fins and refuge-floor ledges stand proud of the façade. As the eye moves past, workstations, meeting tables and cabinets move behind the blinds at different apparent speeds. The first intersected slab clips the furniture. The shader expands its pixel footprint along the ceiling ray to keep thin light panels steady at grazing angles. At a distance each elevation is a single quad with filtered versions of those same features. The distant skyline uses the same suite addresses where the simplified outlines permit. [The CPU and GPU](../src/facade_circuit.hpp) share an integer hash. Only rooms intersecting the local lighting volume inject diffuse light, so an apartment never needs an entry in the streetlamp list.

## Keeping projections clear

[Projection](../src/facade_projection.hpp) clips opposing footprints, posts, roads, elevated footways and sloping decks to a vertical prism growing out of the wall. Opposing frontages each reserve half of a narrow gap. This protects the inside of a bracket as well as its tip. A blade can shorten or disappear. An obstructed window first loses deep fittings such as grilles or air conditioners, then falls back to flush glazing. One test covers a whole clear elevation. Only blocked elevations require further checks by stack or storey. A separate slot on the pier keeps balcony returns clear of sign brackets.

These tests use the shared [scenery index](nature.md#route-clearance). Contact checks cover mapped obstructions and procedural envelopes. The generated windows and balconies remain exterior detail. A recessed upper room is an optical effect. Street-level stores with a walk-in layout use their own interior and opening geometry.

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

At seed 852 the scan finds 280,434 building records, 2,281 applicable shared edges, 90,563 retail rows, 202,010 slots and 10,317 mapped shop labels. The transit checks cover 639 portals, 4,702 public flight segments and 10,840 stop flags. Of 653 slots that intersect a public entry, 298 retain space for a narrower display. These counts refer to the current data snapshot.

The district tests check seeded variation, projecting wings, sign and roof bounds, gallery and factory fittings, and the shared landing at Sai Ying Pun exit C. The optional `--grid` pass walks 24,572 skyline outlines, reconstructs their source edge numbers and checks apartment and office addresses against the street meshes. Of 81,686 exact edge matches, 42,857 have changed index after simplification. A second check counts duplicate window stacks within each office building at least 20 metres tall. The `--scan` pass adds the district finish comparison and terrain checks below projecting signs. The separate scenery test checks swept road and walkway envelopes, including elevated crossings.

The sign tests build 320 cases at both detail levels, check every vertex and bracket corner, and compare the lettering and light across the transition. At seed 852 the scan measured 22,948 rows with projections beyond the pavement and a minimum vertical gap of 4.958 m from the terrain. Of 1,671 rows with the new signs, 1,487 extend beyond 4.28 m. The smallest measured gap on those extensions was 5.089 m. These are geometry checks on the bundled map.

```sh
cmake --build build --target harbour_facade_districts harbour_facade harbour_facade_light harbour_scenery_clearance
build/harbour_facade_light
build/harbour_scenery_clearance
build/harbour_facade_districts --grid
build/harbour_facade_districts --scan
build/harbour_facade --scan
```

The project uses the [Geofabrik Hong Kong extract](https://download.geofabrik.de/asia/china/hong-kong.html) dated 12 December 2026, © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright) under ODbL, and building data from the Hong Kong Lands Department via [CSDI](https://portal.csdi.gov.hk/). See [source credits and terms](sources.md), [station entrances](entrances.md) and [street data](streets.md) for the shared inputs, attribution and redistribution terms. This pass introduces no third-party inputs.

## Native captures

To compare the signs on foot, use `--place mong-kok --weather 5 --quality 3`, then repeat with `--weather 1` or `--quality 0`. From the upper deck of the southbound bus, try `--surface bus-2-2 --surface-ride --surface-time 455.4 --car-view 0 --yaw -.037 --pitch -.016 --fov 44 --weather 5`. The white diffusers, dark lettering and coloured tubes should remain distinct as the bus approaches.

For a nighttime walk past the loggias at Hing Wah Building use `--ground -212.92 -1373.65 -2.8563 .599 --fov 53 --quality 3 --weather 5`. For Bright Star Mansion use `--ground 2095.92 4620.20 .0711 .544`. Compare with `--weather 1` for morning views. For a curtain wall across a narrow street try `--at 539 55 -104 3 -.19 --fov 54`.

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
