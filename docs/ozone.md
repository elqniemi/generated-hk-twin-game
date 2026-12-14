# Ozone, level 118

Start on the covered walk in West Kowloon with `?place=ozone&street&weather=5` in the browser or `./play --place ozone --street --weather 5` in a native build. Look for the brass lift under the blue canopy. Walk up to the call button and press **E** or tap **Use**. The transfer takes you straight to the lounge at blue hour. For a direct start upstairs, use `?place=ozone` or `./play --place ozone`.

The long marble bar is to your right as you arrive. The three openings to your left lead to the terrace. Walk to the middle of the south rail for a view across Victoria Harbour to Central, or take an empty stool at one of the angled window counters. Ferries and city lights use the same live scene as the streets below.

| Control | During the visit |
|---|---|
| **1** | Toggle between walking and jogging. |
| **X** or **Sit / stand** | Sit beside an empty stool or sofa cushion. Press again or move to return to the aisle. |
| **E** at the indoor bar | Order a drink. Watch the bartender prepare it, then use **E** near the serving position to collect it. Each order advances through Yuzu tonic, Lychee frost and Jade cooler. |
| **B** | Cycle between the eye, camcorder, body and 35 mm views. |
| **V** | Change the weather. Rain reaches the terrace and exposed glass. |
| **E** in the lift alcove | Return to the street and restore the previous weather. Look for the lift sign beside the DJ booth. |
| **R** | Return directly to West Kowloon from anywhere in the lounge or on the terrace. |

The building finder also accepts `Ozone` and `ICC`. Press **L** to open it. **Enter** takes you upstairs and **Shift+Enter** puts you outside.

## Viewpoints

From the project root, run `./play` with the options below. Each `--at` pose gives the player's feet in map metres, then yaw and pitch in radians. The two stool approaches start in a clear aisle so you can sit down normally.

| View | Native options |
|---|---|
| Street lift from beside the footbridge | `--at -500.022 5.058 1744.835 2.395 .068 --weather 5` |
| Upper lift alcove | `--at -436.867465 490 1740.983718 -.066108 .036 --weather 0` |
| Arrival along the bar | `--place ozone` |
| Bartender and bottle display | `--at -448.797481 490 1746.978913 -.223788 -.143 --weather 0` |
| Indoor stool, press **X**, then **E** | `--at -448.228185 490 1746.343918 -.066108 -.264 --weather 0` |
| South terrace, facing Central | `--at -445.621367 490 1765.283081 -3.101990 -.19 --weather 0` |
| East terrace counter | `--at -432.315425 490 1754.083321 2.886579 -.171 --weather 0` |
| East counter stool, press **X** | `--at -432.724447 490 1755.301649 2.290086 -.239 --weather 0` |

For a shared browser viewpoint, use the five values separated by commas. The east counter stool is `?at=-432.724447,490,1755.301649,2.290086,-.239&weather=0`. Use the viewpoint on its own, without a `place` parameter.

## Location and interpretation

The [Hong Kong Tourism Board](https://www.discoverhongkong.com/eng/place-to-go/travel.guide-ozone.html) locates Ozone on the 118th floor of The Ritz-Carlton, Hong Kong, at the International Commerce Centre, 1 Austin Road West. [Wonderwall's project account](https://wonder-wall.com/project/246/) describes the sequence of bar, lounge and terrace. The woven ceiling, cut mirrors, faceted bottle recesses and sculpted light columns are original procedural geometry inspired by that interior. The floor plan, furniture, staffing and drinks are interpretations for the game.

The map supplies ICC building `1108242547` and a detailed crown mesh. The game places the floor at the block's 490 m upper datum and orients its terrace along the short southern face. The [hotel overview](https://www.ritzcarlton.com/en/hotels/hkgkw-the-ritz-carlton-hong-kong/overview/) describes views at this height. Treat the playable floor elevation as an approximation. The brass plaques give rounded horizontal distances from the lookout to the mapped centres of Two IFC and the Convention Centre's new wing.

The [MTR Kowloon station map](https://www.mtr.com.hk/archive/en/services/maps/kow.pdf) lists C1 and D1 for the hotel and Elements. The in-game lift is a shortcut on the mapped west-side walk. Its doorway and direct transfer simplify the real hotel approach and sky-lobby change. The simulation does not provide real-world hotel directions.

## Lighting, visibility and checks

The lounge solves indirect light in a room-scale volume. The bottle displays, candles, canopy lights and bar strips contribute to the solve. The higher presets add a room reflection probe and a separate, reduced-resolution view of moving guests and furniture in the polished floor. The reflection pass draws the venue only. The skyline visible through the glazing comes from the live city renderer.

The renderer tests all three window walls against the current camera and, when active, the reflected camera. It can skip drawing the exterior only when both views miss every opening. Changing lenses, turning toward the terrace or crossing a threshold updates these tests immediately.

Run the CPU checks from a native build with testing enabled.

```sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --target harbour_ozone
ctest --test-dir build -R '^ozone$' --output-on-failure
```

The test exercises the lift in both directions, the call button, all three routes to the terrace, the railings, every available seat and the serving sequence. It also checks mesh validity, the indirect light field, and window visibility across the four camera modes and three screen shapes.
