# Café Macchina display models

Include `macchina_car.hpp` and append each exhibit to a separate local `Mesh`. Build once when the room loads, after the game's Latin glyph metrics have been read. The builders do not read the world seed, use randomness or open any files.

```cpp
Mesh car, displayHelmet;
macchina::racecar(car);
macchina::helmet(displayHelmet);
```

Coordinates are metres in a right-handed frame. Both meshes are centred in plan. The nose and visor face −X, +Y points up and Z runs across the car. Place local Y = 0 on the floor or on the top surface of the helmet stand. The four thin wheel pads belong to the car. The case and plinth belong to the room. Rotate the helmet independently about Y to aim the visor.

Use the room's `placeMesh` helper for each placement. It transforms vertex positions, packed normals, box centres and box axes, then rebases both the opaque and transparent indices. The transparent stream carries the contact shadows. Paint uses material 77 with roughness in E, rubber uses 78 and carbon fibre uses 79. The rest uses existing materials, including the game's glyph atlas for fine lettering. Major emblems, lettering and numbers follow the curved surfaces as geometry. There is no separate texture pack.

| Exhibit | Length × width × height (m) | Triangles | Box instances included |
| --- | --- | ---: | ---: |
| No. 8 | 4.640 × 2.024 × 1.054 | 63,485 | 134 |
| Helmet | 0.358 × 0.323 × 0.300 | 8,758 | 0 |

Counts include contact shadows and 12 triangles per box. With the standard glyph table loaded, run the following check from the repository root.

```sh
mkdir -p raw/mac-car
g++ -std=c++17 -O2 -Isrc -Ithird_party tests/macchina_car.cpp src/images.cpp \
    -lglfw -lGLEW -lGL -lSDL2 -o raw/mac-car/geometry
raw/mac-car/geometry
```

The test checks extents, ground contact, orientation, indices, normals, materials, projected glyph coordinates, triangle budgets and deterministic appends to a populated scene. It also checks that both models can be generated without the atlas. In that case the geometric markings remain and the atlas-based lettering is omitted. It needs no graphics context.

For a front three-quarter view in the game, use this capture from the café aisle. The same pose also works with `--samples 1` for a quicker check.

```sh
SDL_AUDIODRIVER=dummy xvfb-run -a ./build/harbour --mute --no-hud \
    --at 1457.07488 4.1240 4321.74139 0.32350 -0.33011 --fov 47 \
    --size 1760 1100 --seed 852 --time 2 --weather 1 --quality 2 --samples 4 \
    --capture shots/mac-car-front.png
```

## Reference and scope

The modelling reference was the user's four photographs of Café Macchina at Centre Point, Wan Chai. The front and rear views establish the car's silhouette, exposed suspension, tread, wing stacks and livery. The room and front views show the yellow helmet in the case. The wheelbase of 3.064 m and other proportions are estimates fitted to the photographs. Hidden mechanical parts, the far side and lettering too small to resolve are interpretations. The models are static exhibits.

The geometry and emblem outlines were drawn in C++ for this project. The photographs remain local reference material. No reference pixels, external meshes, downloaded logos, new fonts or third-party asset packs are distributed with these models.

The models reuse the game's existing [Mapbox Earcut](https://github.com/mapbox/earcut.hpp) triangulator under the [ISC licence](../third_party/earcut.LICENSE). The Latin glyphs in the existing atlas come from Łukasz Dziedzic’s [Lato Bold](http://www.latofonts.com) under the [SIL Open Font License 1.1](../licenses/Lato.txt).
