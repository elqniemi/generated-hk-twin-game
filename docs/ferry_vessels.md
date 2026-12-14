# Passenger vessels and harbour water

The [course and pier notes](ferry_geography.md) cover the shore side of each crossing. Six scheduled boats share three procedural hulls. Each boat carries its own boarding gate, passengers and trail of disturbed water.

## What to look for

| Crossing from Central | Model and references | Walkable interior |
| --- | --- | --- |
| Tsim Sha Tsui | A green and cream double-ended Star Ferry with a wheelhouse at each end. The operator’s [Shining Star dimensions](https://www.starferry.com.hk/en/watertour) provide a 33.76 × 8.6 m size reference. | Two decks of wood benches, rows facing each end, open views through the side bays and a central stair. |
| Cheung Chau | A blue and white 40 × 11 m fast catamaran inspired by [Sun Ferry’s fleet](https://www.sunferry.com.hk/en/sun-ferry/about-us/our-services) and its [Xin Ming Zhu fast ferries](https://www.sunferry.com.hk/assets/files/20260318_Vessel_Information_Eng.pdf). | Two saloons with upholstered seats, pockets, tinted windows, ceiling lights and an open aft terrace. |
| Peng Chau | A navy and lime hybrid catamaran based on the [40 × 10.5 m HKK 1](https://hkkf.com.hk/en/our-fleet/). Its roof carries roughly 30 m² of solar panels, following the [designer’s description of the hybrid pair](https://www.incatcrowther.com/news/news-feed/posts/2024/nov/two-new-state-of-the-art-hybrid-ferries-delivered-to-hong-kong-kowloon-ferry-limited/). | Two saloons and an open aft terrace, with a different beam, cabin trim and glazed forward enclosure. |

These are original game models. The hull lines, access points and cabin layouts are approximations. The playable layouts have 204 seat positions on the Star and 328 on each catamaran. Wider aisles and a shared central staircase leave room for the first-person camera. Real passenger capacities and fleet assignments vary.

## Inside the Star Ferry

On the lower gallery, look along the dark wooden slats towards the brass fasteners and the hinges of the reversible backs. The upper saloon uses pale painted frames, white enamel inserts with star perforations, paired sash windows and a curved ceiling. The [fittings](../src/ferry_star.hpp) use ship-local measurements for the grain, caulk lines and wear. Reflections follow the actual positions of the twin fluorescent tubes even when the camera turns away from them. Fast keeps the slat spacing, inserts and roof ribs with simpler surfaces.

The [vessel test](../tests/ferry_vessel.cpp) checks the picture support at window seat 89, the 45 mm handrail at the portrait mark, the lamp spacing and the clearances around the gallery posts. The picture's contact plane is 511 mm above the deck at full detail and 481.5 mm on Fast. These measurements also apply to the native film camera.

## Navigation and rendering

The [deck layout](../src/ferry_deck.hpp) provides the seat positions, reserved seats, landing heights, 16 individual steps, rail clearances and gate dimensions to both rendering and collision. The local origin rides at the waterline. Positive Z follows the bow and X follows `out(bow)`. The berth-side doors part as the gangway extends over the fixed landing. The opposite doors remain closed.

The renderer caches each hull at four levels of detail. Distant boats use a few hundred triangles and emissive window bands. At the nearest level, [seating visibility](../src/ferry_sight.hpp) tests each bank against the camera and the opening in the upper deck. The stairwell stays visible between decks. Once an occupied seat passes beyond the animation range, a small figure retains its passenger’s clothing, pose and head position. One reusable mesh holds the whole distant group. Meshes, seats and lights are shared across departures. The gangway uses transformed reusable parts. Only the moving passengers and wash need fresh streamed geometry.

The [sea grid](../src/harbour_water.hpp) keeps shared edges between the 160 m central patch and the horizon. Higher settings displace the surface and foam with the same two long waves. Short chop, gusts and capillary ripples resolve per pixel. Fast uses a coarser grid and a four-direction normal field. Bright shore and cabin reflections come from the rendered HDR frame. Objects outside the frame can disappear from these reflections. The sky and water body still contribute at every angle.

The [shoreline pass](../src/harbour_shore.hpp) intersects the existing terrain triangles with the 0.69 m water datum. It samples either side of surveyed walls to select their seaward face and trims inside corners against adjoining dry banks. Natural slopes carry damp sand or weathered stone according to slope, plus a moving edge of broken foam. Vertical walls receive a tide stain and a narrower band of wash. At walking distance an [intertidal shoulder](../src/harbour_shingle.hpp) follows the measured slope into the water. Smoothed contour tangents and natural stone clusters break up the long straight edges of the terrain grid. It reserves the ferry walks and docked hulls, skips surveyed quay tiles and uses separate nearby geometry. The walking heights and collision triangles remain unchanged.

[Wake geometry](../src/ferry_wake.hpp) follows up to 12 seconds of each route. Peaks diverge from the bow while individual propeller trails follow the stern through turns. Reversing a double-ended ferry swaps the wake direction. A route discontinuity terminates the strips. The wash remains visible after the hull passes out of frame. The simulated sea state follows the selected weather and does not model live currents or tides.

## Repeatable checks

From the project root, replace `build` with the native build directory. The captures use a fixed simulation time on each crossing.

```sh
ctest --test-dir build --output-on-failure -R '^(ferry|ferry_vessel|ferry_piers|mobility|quays)$'
node tests/web-shaders.cjs
build/harbour --quality 3 --surface ferry-star-1 --surface-ride --surface-time 115 --car-view 2 --weather 0 --no-hud --capture star.png
build/harbour --quality 3 --surface ferry-cheung-chau-1 --surface-ride --surface-time 780 --car-view 2 --weather 1 --no-hud --capture cheung-chau.png
build/harbour --quality 3 --surface ferry-peng-chau-2 --surface-ride --surface-time 101 --car-view 0 --weather 5 --no-hud --capture peng-chau.png
```
