# Hong Kong street façades

## Integration

The existing city renderer calls `Architecture`, `Edge`, `shell`, `shopRow` and `detailBays` through `src/facade.hpp`. These entry points and the landmark generator are unchanged at the call site. The display cases and door glass use the shared `Mesh::pane` pass and material 47. The rest uses existing materials, atlas textures and instanced boxes. No new texture unit, runtime dependency or CMake target is required.

Include `data/facade_edges.hk` and `data/facade_types.hk` in packaged builds. Both files are optional at runtime. Without them the original nine broad shop categories still work, but coincident podium and tower fronts may overlap and some trades will get generic interiors. Regenerate the files after changes to the corresponding source packs.

- `retail::run(f, i, edge, architecture)` reserves a return at convex shop corners. `retail::layout(f, i, run, architecture)` returns ordered slots. The centre of a slot is `run.b + run.r * slot.x`. Its `kind`, `name`, `w`, `id` and `project` fields are independent of LOD and tile order. Call only for `edge.shop`.
- Shop observations are assigned in projected order to the nearest available bay and take precedence over generated tenants. The layout merges monolingual aliases, splits unambiguous single-field Chinese and English pairs, and favours bilingual observations on crowded edges. Long names fit the sign, including horizontal blades. Chinese blades use complete glyphs from the shared font. A small name-based heuristic gives selected upscale malls broader, stone-clad bays and suppresses street blades. It only changes the trade mix of unmapped spaces.
- Near walls have individually modelled sashes, grilles, AC units, drainpipes, hanging laundry, awnings, transoms, roller gates and trade-specific displays. Medium walls keep the main forms. Far walls use floor-aligned atlas strips and a reduced set of curtain-wall bands. Measured heights are retained. The renderer estimates a plausible storey count when the supplied count conflicts with the height.
- The merchandise, prices, shop opening state, colours and names in empty slots are illustrative. Placement inherits the main pack's street-edge assignment. No claim is made about the floor of a particular indoor business. A shop recess is a street display, independent of walkable interior plans. Slopes, acute corners and partially overlapping footprints can still cause local clipping.

## Data and checks

Run from the project root using the existing extracted data and Python environment. The edge builder needs NumPy and Shapely 2.1. The trade builder only uses the Python standard library. Neither changes the building pack.

```sh
PYTHONPATH=tools .venv/bin/python tools/facade_types.py
PYTHONPATH=tools .venv/bin/python tools/facade_edges.py
g++ -std=c++17 -O1 -Ithird_party -Isrc -o raw/facade-check tests/facade.cpp src/images.cpp -lglfw -lGLEW -lGL -lSDL2
raw/facade-check --scan
```

The trade index stores a length-salted 32-bit FNV-1a key and one category byte for each unambiguous override in `raw/shops.pickle`. Generation checks for collisions. The edge file derives from `data/blocks.hk`. It clips a shorter, nearly coincident wall to the top of the owning solid and transfers its shop observations with corrected coordinates. The current snapshot has 5,914 trade entries, 2,279 coincident fronts and 92 transferred labels. The files total 55,536 bytes.

The standalone checks exercise every shop class, deterministic geometry after LOD changes, valid mesh indices and dimensions, script handling, corner clearances and an Alexandra House overlap. The optional scan checks all street rows for valid widths, contiguous coverage, unique sign text and glyph availability. Specific observation assertions refer to this snapshot.

Sources are the project's Geofabrik Hong Kong extract dated 2026-12-12, © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright) under ODbL, and the Hong Kong Lands Department building data from CSDI used for the shared blocks pack. Retain the project's attribution and redistribution terms for both. The artwork uses only existing project atlases and procedural geometry.

## Glass shader

The full renderer now loads `data/facade.glsl` after the shared shader definitions and before `world.frag`. Include it when packaging the game. The existing branches for materials 21 and 23 share this call.

```glsl
facadeGlass(windows,M,uv,P,n,v,dist,albedo,emit,rough);
```

This reuses the windows atlas and sky function. Quality zero keeps the separate lightweight material path. Higher qualities project a surrogate opposite façade in world space within 295 metres and group lit rooms into suites. Reflections do not trace the actual street geometry. No other material IDs or samplers are needed.

## Native captures

Use the project's current native executable in place of `raw/facade` if needed. The captures use the shared renderer. The fast example explicitly selects quality zero.

```sh
xvfb-run -a raw/facade --no-hud --weather 1 --ground 543 -141 1.53 .29 --capture shots/facade-day.png
xvfb-run -a raw/facade --no-hud --weather 0 --ground 550 -104 -2.35 .32 --capture shots/facade-night.png
xvfb-run -a raw/facade --no-hud --weather 1 --ground -214.58 -1406.46 2.787 .192 --capture shots/facade-sham.png
xvfb-run -a raw/facade --no-hud --weather 1 --ground -642 4164 1.76 .24 --capture shots/facade-central.png
xvfb-run -a raw/facade --no-hud --weather 2 --ground 543 -141 1.65 .17 --capture shots/facade-midnight.png
xvfb-run -a raw/facade --no-hud --weather 1 --ground -541.97 4143.65 -2.546 .16 --capture shots/facade-princes.png
xvfb-run -a raw/facade --no-hud --weather 1 --ground 549.8 -104 3 .089 --quality 0 --capture shots/facade-fast.png
xvfb-run -a raw/facade --no-hud --weather 1 --ground 549.8 -104 3 .089 --quality 2 --capture shots/facade-street.png
xvfb-run -a raw/facade --no-hud --weather 2 --ground 549.8 -104 3 .089 --quality 2 --capture shots/facade-street-night.png
xvfb-run -a raw/facade --no-hud --weather 1 --ground 549.8 -104 3 .089 --quality 2 --size 960 600 --benchmark 18
```

In the last Mong Kok street comparison, the same integrated renderer drew 324,158 triangles with the new façades at high quality and 354,924 with the original generator. Draw calls increased from 296 to 300. Quality zero drew 139,384 triangles in 149 calls with the new façades and 147,417 in 147 calls with the original generator. These counts describe the full view. Software rendering on llvmpipe showed no consistent frame-time gain. The 30 fps target still needs a hardware GPU test.
