# Ultra street displays

## Integration

An active [walk-in shop](retail.md) fills its own interior. The display pass skips these bays so older posters, equipment and counters cannot block the new door or spill into the aisles.

The city renderer includes `ultra_street.hpp`. In `City::update` it appends the detail after `shopRow` and before baking the same `Facing` mesh.

```cpp
if(quality==3 && lod==2 && e.shop) ultraStreet(m,f,i,e,type);
```

The near level determines range. The 43 m Ultra threshold measures horizontal distance to the closest point of the edge. The whole row shares one cache entry, so the far end of a long row can be farther away. Long podiums receive at most sixteen evenly spaced candidate bays. The quality and world seed controls reset the face cache.

The helper reuses the façade's mesh, box instances, transparency pass, lettering atlas, materials and shadow path. It creates no textures, files, dynamic lights, frame callbacks, workers or persistent cache of its own. There is no new collision layer. This hook is the only activation point.

## What to look for

- Fruit stalls carry individual apples, pears, oranges and mandarins in three stepped rows. Selected racks have hanging bunches of bananas. Wider bays have a mechanical scale with a stainless pan or deliveries on a folding hand truck.
- Look for bamboo steamers and siu mai at noodle counters, a milk tea urn at a cha chaan teng, and ribbed lanterns or a queue ticket machine at restaurants. Bakeries have egg tarts and buns. Roast shops hang cooked birds and cuts from separate rails.
- Convenience stores alternate between can dispensers and delivery trolleys. Other displays include apothecary drawers and jars, headphones and cable packs, striped nylon carryalls on wheeled cases and coin-operated capsule machines.

These displays are illustrative. The existing retail layout supplies the business, front width, trade and position. A private stream per slot determines its new fittings. Prices, queue numbers and stock are fictional. No business or route data changes.

## Placement

The shop's existing layout reserves its corner returns. The new fittings follow the same display width, shutter state, poster placement and door handing as the existing shop. Tall fixtures on the opposite side sit beyond the door jamb. The lower fruit tier stays inside the original projecting rack. Fixtures rest on the threshold or an existing shelf, so they follow the same grade correction as the shop.

The helper skips closed shops, clipped faces, house fronts, gallery rows, the custom Macchina entrance and bays over protected approaches. It queries the façade reservations for station doors, public stairs, covered walkways and bus stops before adding stock. This works independently of station and pavement streaming. The checks inherit the accuracy of the original frontage classification, grades and reservations.

## Reproduction

Run from the repository root. This standalone test uses the same image library as the game and needs no OpenGL context.

```sh
cmake -S . -B build-ultra87 -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS_RELEASE="-O1 -DNDEBUG"
cmake --build build-ultra87 --target harbour_ultra_street --parallel 2
ctest --test-dir build-ultra87 -R ^ultra_street$ --output-on-failure
```

The test checks vertex data, indices, normals, instance volumes, clearance, shutter suppression, transit reservations and generated mesh budgets. It rebuilds real rows in reverse order after changing and restoring the world seed. The printed bytes count vertices, indices and instances before view culling. Timings cover warm CPU generation only.

At seed 852 the four sample locations add between 14,711 and 33,958 triangles across the entire near area, including faces behind the camera. The mesh data occupies about 0.45 to 1.09 MiB before allocator, visibility and driver overhead. The test approximates the city's near selection from the building pack. It omits custom landmark filtering and roof adjustments.

Run `build-ultra87/harbour_ultra_street --scan` for the optional citywide pass. It builds and validates one row at a time and estimates nearby mesh residency on a 32 m grid. On the local seed 852 snapshot, 53,808 of 90,626 retail rows received at least one display. The largest sampled neighbourhood used 3.39 MiB of added geometry. A camera between grid points can see a different set of rows.

Use `--quality 3 --seed 852 --no-hud --time 120` with these native camera arguments.

| Scene | Arguments |
| --- | --- |
| Mong Kok fruit shop | `--ground 548.145 -130.98 1.38 -.132 --fov 66` |
| Mong Kok fruit trays | `--ground 548.55 -132.12 1.3826 -.28 --fov 48` |
| Mong Kok scale | `--ground 620.2495 -75.21481 .03833145 -.416073 --fov 40` |
| Mong Kok luggage | `--ground 555.7354 -92.41445 1.607255 -.3932334 --fov 40` |
| Mong Kok lanterns | `--ground 552.46 -99.61 1.3826 -.069 --fov 58` |
| Mong Kok capsule toys | `--ground 555.5159 -93.56757 1.605612 -.2855823 --fov 47` |
| Wan Chai bamboo steamers | `--ground 877.359 4509.683 .1113825 -.4194059 --fov 38` |
| Sham Shui Po dispensary | `--ground -223.5822 -1274.296 -2.226647 -.3128589 --fov 45` |
| Sham Shui Po drinks machine | `--ground -231.872 -1315.697 .9158 -.2841 --fov 47` |
