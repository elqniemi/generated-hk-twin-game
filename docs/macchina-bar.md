# Café Macchina espresso bar

The model is original C++ geometry reconstructed from the four user-supplied photographs of Shop 4, Centre Point, Wan Chai. Photo 1 establishes the speaker pair, shelves, seating and workstations. Photo 2 shows the hinged counter return, nested glasses, display and folded cloth. The remaining views give room context. No source photographs, third-party models, new textures, shader files or data packs are bundled with the bar.

Dimensions come from the supplied room envelope and visual estimates. The appliance mechanisms, labels, display readings, register graphics and items hidden behind people are interpretations. The controls, liquids and machinery are static.

## Integration

Include `src/macchina_bar.hpp` and call `macchina::bar(mesh)` after `db.init()` has loaded the glyph atlas. Before atlas loading the mesh omits its lettering. The function appends to a standard `Mesh`. It uses no random stream, lights or GPU resources of its own. The café room builder places the result once in its static mesh. Opaque triangles, box instances and transparent triangles all need to be transferred.

Local coordinates are metres with the origin on the floor at the centre of the back wall. The front view looks down −Z from (0, 1.52, 6). The room transform used by the fitout maps a local (x, y, z) to (13.60 − x, 0.006 + y, 10.22 − z).

| Feature | Local position or limits (m) |
| --- | --- |
| Rear work surface | Y 0.94, front edge Z 0.681 |
| Clear staff aisle | Z 0.681 to 1.600 |
| Service counter | X −4.290 to 3.396, Z 1.600 to 2.360, top Y 1.070 |
| Right passage | 0.840 clear up to the 0.064 wall lining at X 4.236 |
| Occupied seat in photo 1 | (−1.12, 0.79, 2.94), facing −Z |
| Footrest on that stool | Crossbar centre (−1.065, 0.307, 2.802), top Y 0.318 |

Use `macchina::barSeats` for the five leather surface centres. In left-to-right order their X values are −2.18, −1.64, −1.12, −0.44 and 0.18. All have Y 0.79. Their Z values are 2.85, 2.84, 2.94, 2.85 and 2.85. Index 2 is pulled back, with its leather surface at room coordinates (14.72, 0.796, 7.28). A character rig may use a different hip or foot origin. Clearances describe physical geometry. The room controls pedestrian access.

The metalwork uses materials 71 and 72, leather 74, timber 75, textile 76 and lacquer 77. Material 73 uses opacity. Curved glass goes to the same transparent index buffer as flat `Mesh::pane` surfaces. All text is drawn through `Mesh::text`, including the glyphs wrapped onto canisters.

## Verification

Run the CPU check from the repository root with GNU C++17.

```sh
mkdir -p raw/mac-bar
g++ -std=gnu++17 -O2 -Isrc -Ithird_party tests/macchina_bar.cpp src/images.cpp \
  -lglfw -lGLEW -lGL -lSDL2 -o raw/mac-bar/test-bar
raw/mac-bar/test-bar
```

The `macchina_bar` check covers repeatability across world seeds, appending to an existing mesh, packed normals, triangle area, glyphs, indices, pass assignment, room bounds, staff and passage clearances, speaker placement, seat anchors and the 47,000-triangle budget. With lettering, the bar contributes 39,177 opaque triangles, 4,610 transparent triangles and 242 boxes at 12 triangles each, for 46,691 total.

To reproduce the front view with a native build, use the following from the repository root. The command accounts for the walker's eye height.

```sh
mkdir -p shots
SDL_AUDIODRIVER=dummy xvfb-run -a ./build/harbour --mute --seed 852 --weather 1 \
  --at 1460.31147 4.016 4320.33388 2.841544 -0.013999 --size 1920 1080 \
  --fov 54 --quality 2 --samples 4 --no-hud --capture shots/mac-bar-main.png
```

For the portrait composition of photo 1, keep the same position, set yaw and pitch to `2.84154 0.1185` and use `--size 1320 1653 --fov 93.5`. The following angles were also checked for the walkthrough. Positions and targets are in the bar's local frame, before the room transform.

| Detail | Eye (m) | Target (m) | Vertical field of view |
| --- | --- | --- | --- |
| Counter approach | (3.97, 1.55, 2.94) | (−0.74, 1.00, 1.65) | 62° |
| Grinders and brew groups | (−2.60, 1.58, 2.95) | (−2.10, 1.28, 1.99) | 49° |
| Barista view | (−1.72, 1.51, 1.14) | (−2.11, 1.25, 1.96) | 50° |
| Rotary evaporator | (2.57, 1.73, 2.88) | (2.09, 1.56, 1.93) | 57° |
| Left monitor | (−2.445, 2.18, 1.875) | (−2.445, 2.192, 0.43) | 54° |
