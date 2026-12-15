# Trams, Light Rail, buses and ferries

Press **Y** to open Transit. On a touchscreen choose **More → Transit**. You can also use **Transit** in the city map or the pause menu, or **Trams & buses** on the MTR map. The web launcher has a **Trams and buses** group under **Start at**.

Try **Light Rail → 761P → Visit stop** to stand at Yuen Long. Press **T** to advance to just before the next vehicle arrives. Press **E** when the doors open. The service runs through Tai Tong Road towards Tin Yat. **C** switches between the front seat, a side window and an exterior view.

## Ferries

Press **Y**, then **5**. Use **Left / Right** to choose a crossing and **R** to reverse it. **E** visits the pier. Wait with **T** and board with **E** when the gangway opens. **Enter** in the planner boards a scheduled boat immediately.

To walk the whole approach, open **Central gates** in the [scene guide](walks.md) or start with `--scene gate`. Walk through the contactless readers, turn left with the railing, then bear right around the covered stair. Follow the ramp downhill to the flat boarding platform. **T** waits for the next boat. Walk onto the open gangway or press **E**. The boarding prompt appears within 2.55 m of the landing and clears just under three seconds before departure so there is time to cross. At the open doorway on the lower deck you can walk back across to the pier.

| Service | Central departure | Other end | Boat | Scheduled crossing |
|---|---|---|---|---|
| CC | Pier 5 | Cheung Chau | Sun Ferry fast catamaran | 37 min 30 s |
| PC | Pier 6 | Peng Chau | HKKF hybrid catamaran | 27 min 30 s |
| STAR | Pier 7 | Tsim Sha Tsui | Double-ended Star Ferry | 9 min |

You start just inside the gangway with free movement. Walk into the aisle and follow it aft to the bottom of the central stairs. Turn back towards the bow to climb to the upper deck. **X** sits beside an empty seat or stands up. **C** cycles the passenger, rail and exterior views. **T** accelerates the timetable while preserving normal foot speed and rain. The multiplier eases near each berth and reaches 12× on the Star Ferry and 48× on island sailings. The boat puts you ashore at your destination. Turn around at the gate to catch the return service.

On touchscreens use **Rail**, **Wake** and **Deck** to move between views. Tap **Speed up** to advance the timetable and **1× speed** to return to normal. The joystick is available when you are standing on deck.

The ferries are passenger services. The [boat notes](ferry_vessels.md) and [geography guide](ferry_geography.md) cover the modelled vessels, operator references and simulated times.

## See Nathan Road through rain

Start the [upper-deck scene](walks.md) on High or Ultra. In a native build, launch `--scene nathan`. In a browser, add `?surface=bus-2-2&mode=ride&surface-time=450&yaw=-.258&pitch=-.119&fov=49&weather=5&quality=2&scale=auto`. Press **2** or tap **More → Focus rain** for the drops on the window. Press again to focus on signs outside. **C** changes view. The camera resets to street focus when you leave the cabin.

Use `--scene driver` to start at a stop on the same route. Rain collects on the unswept areas of the windscreen. The wiper arms and the clear area follow the same motor phase. The driver's view stays focused on the road.

## Choose a trip

1. Select the vehicle type and a service. **Near me** finds a nearby departure in this mode. **Reverse** selects the return pattern where there is one. Check the headsign, especially at termini where several services use the same tracks. Press **F** or click **Stop or line** to search the selected mode in English or Traditional Chinese. Try **761P**, **Yuen Long** or **元朗**. Use **Up / Down** and **Enter** to choose a match, or **Esc** to clear the search.
2. Select **Board here**, then pick a stop from the list or the map. Select **Get off** and pick a later stop. The search now shows only later stops on this service. The bright section is the selected ride. Arrows mark the direction and white vehicle markers follow scheduled runs. Times next to the stops count from departure. Arrival countdowns use minutes and seconds.
3. **Walk** guides you to the boarding point. **Visit stop** takes you there immediately. **Ride now** advances to a scheduled pickup and puts you in the vehicle. **Drive** starts you at the chosen stop with the doors closed.

At a shared stop, the departures board highlights the selected line and shows up to two other arrivals. **X** cycles through the available services. On touchscreens choose **More → Change line**. Use **T** to wait and **E** to board the highlighted service. You can reach these stops on foot without opening Transit.

On trams, Light Rail and buses, **T** switches between normal speed and 4× speed between stops. **E** requests the next stop, cancels the request or lets you get off when the doors are open. At your chosen exit you get off automatically. Light Rail passengers arrive on the boarding platform. Follow the yellow-edged stairs at the end of the island to the street. At a few elevated stops only one end has room for a flight clear of traffic.

### Directions from the city map

From the street at Sai Ying Pun, open **M**, search for **Wan Chai** and choose **Directions**. When a direct service fits the trip, the panel offers a tram, Light Rail or bus option alongside the walking and MTR previews. Select the card or press **Y** to see the service, walks and exit stop. **Guide** starts on foot. Use **T** and **E** at the boarding stop. On arrival the map resumes walking guidance to the original destination. **Ride now** skips the initial walk and keeps the final one. Getting off early ends that plan.

Suggestions check the walking graph at both ends, including connections to the nearest mapped paths. They cover one vehicle ride. The planner ranks a shortlist of nearby stop pairs using the game clock, ride time and walking time. A short journey, a disconnected path or a destination outside the selected service area can have no suggestion. You can still browse all routes with **Y** during play.

## Driving

| Control | Effect |
| --- | --- |
| W, S, Space | Accelerate, brake, apply the handbrake |
| A, D | Take over steering from the bus route guide. Trams and Light Rail stay on the rails |
| E | Open or close doors while stopped by a stop. Wait for them to close before accelerating |
| C, mouse | Cycle chase, cab and nose cameras. Look around |
| R | Recover on the route and restore bus steering assistance. At the terminus start the return service or repeat the loop |
| U | Leave when stopped at a platform. Buses can also stop beside a clear street |
| Esc | Show controls for driving or riding |

The minimap shows the running line and the next stops. The route guide slows the vehicle before tight bends and brakes behind slower traffic. A bus driver also sees left and right turn cues with the distance to the turn. Watch the distance and braking cue on the driver display. You decide when to stop and operate the doors. On a bus in manual steering mode, hold the brake while stationary to reverse. On touchscreens use **Gas**, **Brake**, **Hold**, **Doors** and **More → Leave vehicle**.

In the planner, **1–5** switch modes, **Left / Right** change lines, **Up / Down** or **Page Up / Down** move through stops, **Tab** changes the end of the trip being edited, **Home** selects a nearby stop and **R** reverses the direction. **G** starts walking guidance, **E** visits the stop, **Enter** rides and **Shift+Enter** drives on land.

## Included services

The game has 50 directions and 1,068 stop calls. The 44 land directions cover about 366 km. The six ferry directions add about 69 km. A stop shared by three services counts once for each service. Route lengths include shared and return tracks.

| Type | First direction ID | Service |
| --- | --- | --- |
| Hong Kong Tramways | `tram-kt-skw-1` | Kennedy Town → Shau Kei Wan |
| | `tram-kt-hv-1` | Kennedy Town → Happy Valley |
| | `tram-hv-skw-1` | Happy Valley → Shau Kei Wan |
| | `tram-wm-skw-1` | Western Market → Shau Kei Wan |
| | `tram-st-cwb-1` | Shek Tong Tsui → Causeway Bay |
| | `tram-st-np-1` | Shek Tong Tsui → North Point |
| Light Rail | `lrt-761p-1` | Yuen Long → Tin Yat |
| | `lrt-610-1`, `lrt-614-1`, `lrt-615-1` | Yuen Long → Tuen Mun Ferry Pier by different routes |
| | `lrt-751-1` | Tin Yat → Yau Oi |
| | `lrt-505-1` | Siu Hong → Sam Shing |
| | `lrt-507-1` | Tuen Mun Ferry Pier → Tin King |
| | `lrt-614p-1`, `lrt-615p-1` | Siu Hong → Tuen Mun Ferry Pier |
| | `lrt-705-1`, `lrt-706-1` | Tin Shui Wai loops |
| Green minibus | `gmb-27m-1` | Mong Kok Station → Lok Man Sun Chuen |
| | `gmb-74-1` | Yuen Long (Fook Hong Street) → Shing Uk Tsuen |
| | `gmb-12-1`, `gmb-13-1` | Sai Wan loops from Kwun Lung Lau and Ka Wai Man Road |
| Double-decker | `bus-2-1` | Star Ferry → So Uk Estate |
| | `bus-5b-1` | Felix Villas → Hong Kong Stadium |
| | `bus-5b-short-1` | Kennedy Town → Causeway Bay |
| Ferry | `ferry-cheung-chau-1` | Central Pier 5 → Cheung Chau |
| | `ferry-peng-chau-1` | Central Pier 6 → Peng Chau |
| | `ferry-star-1` | Central Pier 7 → Tsim Sha Tsui |

Use `-2` in place of `-1` for a separately mapped return, except for the four loops. Stops are numbered from 1. The short 5B terminates by Sogo and returns from Yee Wo Street.

```sh
./play --surface ferry-star-1 --surface-ride --surface-time 230 --weather 0
./play --surface ferry-cheung-chau-2 --surface-visit
./play --surface ferry-peng-chau-1 --surface-ride --weather 1
./play --surface tram-kt-skw-1 --surface-stop 12 --surface-to 17 --surface-ride
./play --surface lrt-761p-1 --surface-drive
./play --surface gmb-27m-1 --surface-visit
./play --surface bus-2-1 --surface-ride --surface-time 45 --car-view 2
./play --station SYP --street --directions WAC --via-surface
```

In the browser, `?surface=ferry-star-1&mode=ride&surface-time=230&view=1&weather=0` starts at the rail. All six ferry IDs work with `mode=ride`, `mode=visit` or the planner. Use `view=2` for the exterior camera. Omit `view` to walk.

On the web, `?surface=lrt-761p-1&mode=drive` starts at Yuen Long. Other launch IDs are `tram-kt-skw-1`, `gmb-27m-1` and `bus-2-1`. Omit `mode` to open the planner, or use `ride` or `visit`. Try `?station=SYP&street=1&directions=WAC&via=surface` for the map example.

## Feed and limitations

Routes, stop locations and intervals come from these sources.

* © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright), [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/). The [Geofabrik Hong Kong extract](https://download.geofabrik.de/asia/china/hong-kong.html) supplies the ordered ways of each directed relation, Light Rail stop nodes and bus platforms. The importer keeps return trips as separate patterns, including the approaches on one-way streets.
* The [Transport Department of the Hong Kong SAR Government](https://data.gov.hk/en-data/dataset/hk-td-tis_11-pt-headway-en) supplies the [English GTFS archive](https://static.data.gov.hk/td/pt-headway-en/gtfs.zip) and [Traditional Chinese stop table](https://static.data.gov.hk/td/pt-headway-tc/stops.txt) under the [DATA.GOV.HK terms](https://data.gov.hk/en/terms-and-conditions). The importer joins tram stops in trip order and takes the Wednesday interval nearest noon for each tram and bus direction. The archive used here contains files dated 8 December 2026.
* [MTR Light Rail](https://www.mtr.com.hk/en/customer/services/lt_bus_index.html) and its [service frequencies](https://www.mtr.com.hk/en/customer/services/train_service_index.html) inform the representative Light Rail intervals. These are stored in the importer. The [Transport Department annual digest](https://www.td.gov.hk/mini_site/atd/2025/en/section5-12.html) documents the Island tramway.
* See [world sources](sources.md) for terrain and streets, [street scenery](streets.md) for stop flags and [road traffic](traffic.md) for the separate ambient vehicles.

Arrivals are simulated continuously. There is no live API, real-time delay information, fare calculation, operating calendar or complete bus network. Stop dwell, speeds, acceleration, departure phases, gradients, overhead clearances and platform access are approximations for gameplay. The timetable, map, visible fleet and passenger motion use the same clock and distances. Background traffic has its own circuits. Board services through the stop prompt or the planner.

The rail mesh, passenger services and driver use one fitted track profile. The generator joins mapped rail fragments across tile boundaries and preserves separate heights at flyovers. Paved crossings omit sleepers. Longer spans reserve room for the vehicles below, and the generator moves their piers and overhead wire masts away from roads. The road and footbridge generators use these same track heights to clear the contact wire. At shared crossings the pedestrian deck stays at rail level with an opening in each guardrail. See [walkways](walkways.md) for the public footbridge and stair survey.

## Rebuilding and checking

The bundled packs work offline. To regenerate them, first prepare the project's terrain, OpenStreetMap road import, bridge profiles, pavement and street survey data. The importer needs `raw/hong-kong-latest.osm.pbf`, `raw/roads.pickle` and `raw/profiles.pickle`. Use the same Python environment as the road tools with Python 3.11+, NumPy, Shapely 2, pyproj, osmium, OpenCV and SciPy. Rebuild `rail_profiles.hk` before `highways.hk`. The lane fitter reads the rail stops from `surface_transit.hk` to avoid its platforms. When starting without this pack or changing the stop survey, run the feed generator once without `--fit` before fitting bus lanes.

```sh
.venv/bin/python tools/rail_profiles.py
.venv/bin/python tools/highways.py
cmake --build build --target harbour_surface_fit
.venv/bin/python tools/surface_transit.py --fit build/harbour_surface_fit
cmake --build build --target harbour_surface_transit harbour_surface_driver
ctest --test-dir build -R '^surface_(transit|driver|routes)$' --output-on-failure
```

The transit checks walk the generated stairs at all 144 Light Rail islands in both directions. They also check overhead and at-grade crossings, including Castle Peak Road, Eastern Street and Shau Kei Wan. The driving checks include taking the wheel at an occupied stop, reversing, door interlocks and recovery on the route. The longer `surface_routes` check drives every direction to its terminus and checks the bus body for obstructions every half metre.

The native fitter checks bus lanes against the game's road, building and roadside collision data. The importer downloads missing source tables into `raw/surface-transit/` and prints source SHA-256 digests. To reuse locally generated relation and lane caches for the same source versions, add `--cache`. Refresh the source files and rebuild without that flag after changing the source survey. Updated service IDs or stop orders can require changes to the importer and coverage tests.

| Source file | SHA-256 used for this pack |
| --- | --- |
| `hong-kong-latest.osm.pbf` | `250f276cb5d546bf70b3e2e91f3ff299d759e5b0e9b9adfc5d950490c1a0c82c` |
| `gtfs.zip` | `ecdbdd13c6b0ff8589ecfe9a3aec9ce3c7c88018d41b9847c8ea794f24b8064b` |
| `stops_tc.txt` | `235a682882ff1d299bfb45484def023552f5ff9e8cab3ffce87b98d56222a6b1` |
