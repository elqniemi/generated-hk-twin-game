# Passenger vessels and harbour water

The [course and pier notes](ferry_geography.md) cover the shore side of each crossing. Six scheduled boats share three procedural hulls. Each boat carries its own boarding gate, passengers and trail of disturbed water.

## What to look for

| Crossing from Central | Model and references | Walkable interior |
| --- | --- | --- |
| Tsim Sha Tsui | A green and cream double-ended Star Ferry with a wheelhouse at each end. The operator’s [Shining Star dimensions](https://www.starferry.com.hk/en/watertour) provide a 33.76 × 8.6 m size reference. | Two decks of wood benches, rows facing each end, open views through the side bays and a central stair. |
| Cheung Chau | A blue and white 40 × 11 m fast catamaran inspired by [Sun Ferry’s fleet](https://www.sunferry.com.hk/en/sun-ferry/about-us/our-services) and its [Xin Ming Zhu fast ferries](https://www.sunferry.com.hk/assets/files/20260318_Vessel_Information_Eng.pdf). | Two saloons with upholstered seats, pockets, tinted windows, ceiling lights and an open aft terrace. |
| Peng Chau | A navy and lime hybrid catamaran based on the [40 × 10.5 m HKK 1](https://hkkf.com.hk/en/our-fleet/). Its roof carries roughly 30 m² of solar panels, following the [designer’s description of the hybrid pair](https://www.incatcrowther.com/news/news-feed/posts/2024/nov/two-new-state-of-the-art-hybrid-ferries-delivered-to-hong-kong-kowloon-ferry-limited/). | Two saloons and an open aft terrace, with a different beam, cabin trim and glazed forward enclosure. |

These are original game models. The hull lines, access points and cabin layouts are approximations. The playable layouts have 204 seat positions on the Star and 328 on each catamaran. Wider aisles and a shared central staircase leave room for the first-person camera. Real passenger capacities and fleet assignments vary.

## Leaving Central on the Star Ferry

The rounded deckhouses, rows of pale lifebuoys and black-capped cream funnel follow the silhouettes in [this photograph of Silver Star](https://www.battered-suitcase.com/post/hong-kong-s-star-ferry-struggling-to-stay-afloat) and [the side view of Morning Star](https://www.hongkonghike.com/comprehensive-history-hong-kong-star-ferry/). The playable boat combines those visual references with the dimensions above. The consoles, mast fittings and deck equipment are original approximations. The model contains no photographic cutouts.

At either end, look through the wheelhouse glass to the controls and opposite shore. The green bulwarks follow the hull’s actual section lines. The [roof and fittings](../src/ferry_topside.hpp) use vessel coordinates in metres, so the [paint finish](../data/shaders/ferry.glsl) keeps seams, runoff and contact shadows in place through a turn. Fast retains the glazing, flotation rings, curved roof, vents and two masts. Higher settings add wipers, louvres, retaining tapes, mooring lines and a curved funnel emblem. The two distant levels simplify the glazing to opaque panels.

The same ship cache serves every departure. Its four levels use 402, 2,618, 17,164 and 75,562 triangles, including all seats before visibility culling. The [geometry checks](../tests/ferry_vessel.cpp) cover the submerged stations, the side plates on each end, roof coordinates, glazing, fixture clearances and all four mesh budgets.

## Inside the Star Ferry

On the lower gallery, look along the dark wooden slats towards the brass fasteners and the hinges of the reversible backs. The upper saloon uses pale painted frames, white enamel inserts with star perforations, paired sash windows and a curved ceiling. The [fittings](../src/ferry_star.hpp) use ship-local measurements for the grain, caulk lines and wear. Reflections follow the actual positions of the twin fluorescent tubes even when the camera turns away from them. Fast keeps the slat spacing, inserts and roof ribs with simpler surfaces.

The [vessel test](../tests/ferry_vessel.cpp) checks the picture support at window seat 89, the 45 mm handrail at the portrait mark, the lamp spacing and the clearances around the gallery posts. The picture's contact plane is 511 mm above the deck at full detail and 481.5 mm on Fast. These measurements also apply to the native film camera.

## The two island cabins

At Pier 5, look down the walnut centre passage of the Cheung Chau boat. Blue outer seats frame wine-coloured inner banks. The ceiling has amber coves, round recessed lights and narrow ventilation grilles. The colour arrangement draws on [am730’s photographs at the 2024 fleet launch](https://www.am730.com.hk/article/432760).

At Pier 6, the Peng Chau boat has navy and turquoise seating, red cloth folded over the end rows, a pale vinyl floor and cool square downlights. The references were [Hong Kong Commercial Daily’s photographs of HKK 1](https://www.hkcd.com.hk/content_app/2024-06/18/content_8643135.html) and its [coverage of the three new boats](https://www.hkcd.com/newsTopic_content.php?id=8624804). The colour blocking, console trim, floor materials and passenger signs interpret those interiors for the shared game layout. Individual ferries on a route can have different fittings.

The [saloon meshes](../src/ferry_catamaran.hpp) use the existing vessel finishes and light positions. Fast shares a grounded support under each bank. At higher settings the backrests have shaped shoulders and contrast bindings, and the seat frames have individual armrests. The boarding mat, sill trim and overhead panels follow the opening for the stairs and the sliding gates. [Cabin tests](../tests/ferry_vessel.cpp) check the 328 seat positions, lighting, gate passes and mesh storage. They also check the Star Ferry’s vertex, index and instance counts at all four levels.

## Navigation and rendering

The [deck layout](../src/ferry_deck.hpp) provides the seat positions, reserved seats, landing heights, 16 individual steps, rail clearances and gate dimensions to both rendering and collision. The local origin rides at the waterline. Positive Z follows the bow and X follows `out(bow)`. The berth-side doors part as the gangway extends over the fixed landing. The opposite doors remain closed.

The renderer caches each hull at four levels of detail. Distant boats use a few hundred triangles and emissive window bands. At the nearest level, [seating visibility](../src/ferry_sight.hpp) tests each bank against the camera and the opening in the upper deck. The stairwell stays visible between decks. Once an occupied seat passes beyond the animation range, a small figure retains its passenger’s clothing, pose and head position. One reusable mesh holds the whole distant group. Meshes, seats and lights are shared across departures. The gangway uses transformed reusable parts. Only the moving passengers and wash need fresh streamed geometry.

The [sea grid](../src/harbour_water.hpp) keeps shared edges between the 160 m central patch and the horizon. Higher settings displace the surface and foam with the same two long waves. Short chop, gusts and capillary ripples resolve per pixel. Fast uses a coarser grid and a four-direction normal field. Bright shore and cabin reflections come from the rendered HDR frame. Objects outside the frame can disappear from these reflections. The sky and water body still contribute at every angle.

The [shoreline pass](../src/harbour_shore.hpp) intersects the existing terrain triangles with the 0.69 m water datum. It samples either side of surveyed walls to select their seaward face and trims inside corners against adjoining dry banks. Natural slopes carry damp sand or weathered stone according to slope, plus a moving edge of broken foam. Vertical walls receive a tide stain and a narrower band of wash. At walking distance an [intertidal shoulder](../src/harbour_shingle.hpp) follows the measured slope into the water. Smoothed contour tangents and natural stone clusters break up the long straight edges of the terrain grid. It reserves the ferry walks and docked hulls, skips surveyed quay tiles and uses separate nearby geometry. The walking heights and collision triangles remain unchanged.

[Wake geometry](../src/ferry_wake.hpp) follows up to 12 seconds of each route. Peaks diverge from the bow while individual propeller trails follow the stern through turns. Reversing a double-ended ferry swaps the wake direction. A route discontinuity terminates the strips. The wash remains visible after the hull passes out of frame. The simulated sea state follows the selected weather and does not model live currents or tides.

## Repeatable checks

From the project root, replace `build` with the native build directory. The captures use a fixed simulation time on each crossing. To compare the same departure on all four settings, keep the camera arguments fixed and vary `--quality` from 0 to 3.

```sh
ctest --test-dir build --output-on-failure -R '^(ferry|ferry_vessel|ferry_piers|mobility|quays)$'
node tests/web-shaders.cjs
build/harbour --scene cheung --quality 3 --samples 5 --no-hud --size 1440 810 --capture cheung-cabin.png
build/harbour --scene peng --quality 3 --samples 5 --no-hud --size 1440 810 --capture peng-cabin.png
build/harbour --scene star --surface-time 58 --car-view 2 --yaw 2.531 --pitch -.203 --fov 43 --no-hud --quality 3 --size 1280 720 --capture leaving-central.png
build/harbour --scene star --surface-time 82 --car-view 2 --yaw -.563 --pitch -.329 --fov 43 --no-hud --quality 3 --size 1280 720 --capture star-bow.png
build/harbour --quality 3 --surface ferry-star-1 --surface-ride --surface-time 115 --car-view 2 --weather 0 --no-hud --capture star.png
build/harbour --quality 3 --surface ferry-cheung-chau-1 --surface-ride --surface-time 780 --car-view 2 --weather 1 --no-hud --capture cheung-chau.png
build/harbour --quality 3 --surface ferry-peng-chau-2 --surface-ride --surface-time 101 --car-view 0 --weather 5 --no-hud --capture peng-chau.png
```
