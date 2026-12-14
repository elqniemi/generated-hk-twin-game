# Finding a way through Hong Kong

Press **M** or **Tab** to open the city map. Type **Central**, **中環**, **CEN J3**, **Sai Ying Pun A2** or **西營盤站出口A2**. Search also understands building names, addresses and places. If the result you need is missing, choose **Search buildings** or use **L** for the [building directory](directory.md).

## From Sai Ying Pun to Central

1. Search for **SYP A2** and press **Enter** to arrive on the pavement. **SYP A1** reaches the other street entrance.
2. Open **M** again. Search for **Central**. Select **J3** in the exit strip, or choose **Floor plan** to see how the entrances and platforms connect.
3. Choose **Directions**. Switch between **Walk** and **MTR**. Select a step to locate its crossing, staircase, boarding platform or change of trains on the map. **Fit route** or **Home** shows the entire trip. The preview leaves the clock and current waypoint alone.
4. Choose **Start guidance** or press **Enter**. Follow the markers to the station. **E** operates lifts and boards or leaves a train when the doors are open. At Central, follow the exit guide to the street. **J** cancels the destination.

When a direct surface service connects two practical walks, **Directions** also shows a tram, Light Rail or bus option. Try Sai Ying Pun to Wan Chai. Select the card or press **Y** to preview boarding and exit stops. **Guide** starts the walk to the platform. **T** waits and **E** boards. Guidance resumes at the exit stop for the walk to the destination. See [surface transit](surface_transit.md) for all service directions and controls.

The same trip can start from the command line or the browser launch screen.

```sh
build/harbour --station SYP --exit A2 --directions 'Central J3' --via-mtr
build/harbour --station SYP --exit A1 --directions 'Central J3'
build/harbour --station CEN --floor-plan
build/harbour --place mong-kok --waypoint Macchina --via-mtr
```

Append `?station=SYP&exit=A2&directions=Central%20J3&via=mtr` to the game URL. The launch screen lets you adjust the starting station, arrival and quality before loading. Clipboard paste works in the map, rail and building searches.

## Controls

| Where | Control | Action |
| --- | --- | --- |
| City map | Drag and scroll | Pan and zoom around the pointer |
| City map | Click a building or open ground | Inspect the building or drop a pin |
| City map | Star | Save or remove a place |
| City map | Enter | Go to the selected platform, exit or place |
| City map | Shift+Enter | Arrive outside a station |
| City map | Ctrl+Enter or Cmd+Enter | Set a waypoint without fast travel |
| City map | Home | Centre on the player |
| Search | Up, Down, Page Up, Page Down | Move by a row or a page |
| Search | Backspace, Delete | Remove a character or clear the search |
| Directions | Left, Right | Compare walking with rail where both are available |
| Directions | Up, Down, Page Up, Page Down | Inspect a leg of the route |
| Directions | Esc | Return to the destination with the previous guidance intact |
| Playing | Z, O | Switch minimap scale and orientation |
| Playing | G | Guide to or from a station platform |
| Playing | I | Inspect the nearby station or the current building floor |
| Floor plan | Page Up, Page Down | Inspect adjacent levels |
| Floor plan | Enter, Shift+Enter | Guide to a selection or travel to the selected station location |
| Playing | K | Open the rail network and departure selector |

The minimap changes with the player. It shows street detail near the ground, station or building plans indoors and a lane display inside a [harbour road tunnel](road_tunnels.md). Discover the [McLaren](driving.md) to unlock **M → Drives**. Each drive offers both directions and starts at a surface approach. The driving route follows the road graph.

The local profile holds the car unlock and up to 24 stars. Native builds use the SDL per-user preferences directory for Harbour, Hong Kong. Browser builds use local storage for the current origin. A different tunnel hostname or browser profile has separate progress. Capture, benchmark and replay runs use temporary profiles so opening a demonstration cannot change a player's collection.

## Where the map comes from

The [map compiler](../tools/cartography.py) renders coastlines, parks, surveyed footprints, roads and terrain into a 4096 × 3072 relief at 15.625 metres per pixel. The game overlays vector streets, labels, building volumes, rail lines and exits at closer scales. Their positions use the same local Hong Kong 1980 Grid coordinates as the 3D world.

The [routing compiler](../tools/routes.py) produces two separate graphs. The pedestrian graph has 1,072,572 vertices and 2,269,604 directed segments. Connections use measured XYZ positions so a bridge and a path below can occupy the same map position. The Lands Department's PedestrianRouteID supplies 6,905 names on 1,274,668 directed segments. The compiler prefers the recorded street name and uses a named park, estate or similar facility if appropriate. It leaves anonymous sections blank. Short names appear in English and traditional Chinese together. The vehicle graph has 621,249 vertices and 991,368 directed segments. It uses OpenStreetMap road direction, fitted bridge profiles and the six modelled harbour tunnel bores.

The game computes paths locally. Moving away from the guide triggers a fresh search. When a continuous walking route is unavailable, the planner can offer rail. A bearing without a linked route indicates a gap in the network. The route is a game aid. Private gates, construction, missing vertical links and tight overlapping geometry can block individual paths. Journey times are simulated.

## Rebuild and check

A normal game build uses the committed files. To regenerate them, first prepare the source [geographic data](sources.md), roads and parks caches, terrain, pedestrian packs, road profiles and exit catalogue. The routing compiler reads the outdoor pedestrian geodatabase under `raw/52265/`. Regenerate the glyph atlas last so it includes the new names.

```sh
.venv/bin/python tools/cartography.py
.venv/bin/python tools/routes.py
.venv/bin/python tools/letters.py
cmake --build build --parallel 4
ctest --test-dir build -R 'atlas|wayfinding|floor_map|walking_cue|road_routes|entrance_strides|door_to_door' --output-on-failure
build/harbour_wayfinding --all
build/harbour_entrance_strides --all
build/harbour_door_to_door --all
```

The [entrance checks](entrances.md) cover every physical opening in the pack. The full journey replay uses each of the 594 named exits once as an origin and once as a destination. It exercises the walking guide, turnarounds, lifts, train boarding, interchanges and the return to street level. It samples 594 journeys, a subset of all possible pairs.

The route search test also checks 123 neighbouring station pairs. All 123 have a motor route and 108 have an uninterrupted walking route in the graph. The planner tries other nearby road segments if an initial one-way drop-off has no usable connection. Direction restrictions still apply. The test checks graph connectivity. A route can have an obstacle in the 3D world even when its graph is connected.
