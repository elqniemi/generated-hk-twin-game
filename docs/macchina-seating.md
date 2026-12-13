# Macchina seating

Include `macchina_seating.hpp`. The two functions append to an existing `Mesh` and use the project's letter atlas via `Mesh::text`. Call them after `db.init()`. No additional asset loading or rendering API is required.

```cpp
Mesh loungeItem, diningItem;
macchina::lounge(loungeItem);
macchina::dining(diningItem);
```

Build the dining set once and reuse it for each two-top. Keep the opaque indices, transparent indices, instanced boxes and packed normals together when placing either item. Use the same rigid transform for seat positions and the rotation alone for facing vectors. The room owns lighting, patrons and collision. The builders do not read or advance the world RNG.

| Group | Opaque triangles | Transparent triangles | Boxes | Total triangles | Budget |
| --- | ---: | ---: | ---: | ---: | ---: |
| Lounge | 30,932 | 90 | 67 | 31,826 | 32,000 |
| Dining | 4,300 | 246 | 18 | 4,762 | 4,800 |

## Local placement in metres

Y is vertical. The origin is at floor level in the centre of each group. Seen from positive Z towards negative Z, the lounge bench is on the left. The rug is 4.16 × 2.76 m and its surface is 12 mm above the floor. The table cluster has six stepped blocks. These conservative XZ bounds enclose the solids and exclude the rug and contact shadows.

The lightweight `macchina_seating_layout.hpp` header exposes `macchina::loungeBounds` in the order below and a single `macchina::diningBounds`. Each has `vec2 minXZ` and `vec2 maxXZ`. Transform the player into local space before testing these rectangles.

| Lounge solid | X minimum | X maximum | Z minimum | Z maximum |
| --- | ---: | ---: | ---: | ---: |
| Bench | -2.04 | -1.10 | -1.25 | 1.09 |
| Far olive chair | 0.90 | 2.04 | -1.28 | -0.17 |
| Near olive chair | 0.96 | 2.05 | -0.15 | 0.96 |
| Left ottoman | -0.67 | -0.01 | 0.72 | 1.34 |
| Right ottoman | 0.01 | 0.67 | 0.74 | 1.35 |
| Coffee tables and decor | -0.71 | 0.71 | -0.92 | 0.53 |

The dining top spans X ±0.42 m, Z ±0.35 m at Y 0.744 m. The two cantilever chairs span X ±0.24 m and absolute Z 0.36–0.98 m on opposite sides. One combined XZ rectangle of ±0.42 m by ±0.99 m covers the set.

`macchina::loungePlaces` and `macchina::diningPlaces` contain `SeatAnchor` values. Field `p` marks the cushion contact point. Offset the character root according to the sitting pose. Field `facing` is a unit horizontal vector. The table lists them in array order.

| Seat | Contact point (X, Y, Z) | Facing (X, Z) |
| --- | --- | --- |
| Bench far | (-1.550, 0.368, -0.846) | (1, 0) |
| Bench centre | (-1.550, 0.393, -0.080) | (1, 0) |
| Bench near | (-1.550, 0.378, 0.686) | (1, 0) |
| Olive far | (1.485, 0.309, -0.745) | (-0.976, 0.219) |
| Olive near | (1.516, 0.305, 0.421) | (-0.987, -0.158) |
| Ottoman left | (-0.342, 0.411, 1.029) | (0, -1) |
| Ottoman right | (0.342, 0.411, 1.047) | (0, -1) |
| Dining far | (0, 0.436, -0.627) | (0, 1) |
| Dining near | (0, 0.436, 0.627) | (0, -1) |

## Construction and checks

The mesh uses the café's steel, hide, walnut, textile and lacquer finishes (71, 74–77). Clear surfaces use material 73 on transparent panes, with opacity stored in E. The curved upholstery, welt, quilt channels, metal bends, fern and tabletop pieces are procedural. The form and colours were estimated from the user-supplied photographs of Shop 4, Centre Point, Wan Chai. Concealed hardware, the lower ottoman profiles, small print and the miniature inside the case are interpretations. No source photographs or third-party assets were added.

Run the standalone CPU checks from the repository root.

```sh
mkdir -p raw/mac-seating
g++ -std=gnu++17 -O2 -Isrc -Ithird_party tests/macchina_seating.cpp src/images.cpp \
  -lglfw -lGLEW -lGL -lSDL2 -o raw/mac-seating/test
raw/mac-seating/test
```

The test includes both index buffers and 12 triangles per instanced box in the totals. It checks overall dimensions and collision bounds, index offsets on append, material passes, face normals, finite data, seed independence and seat heights against the tessellated surfaces.
