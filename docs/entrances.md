# Walking into the MTR

Open **M**, type a station name in English or Chinese or enter its code. Choose a named exit below the map for a street arrival. **Enter** on a station goes to a platform and **Shift+Enter** goes to the default street entrance. **K** opens the rail timetable and interchange planner. Press **G** to see a route to a departure platform. Markers are depth-tested against the scene, so a transfer that doubles back below a concourse disappears behind the floor. The distance shown follows the turns, stairs and lift segments. Press **E** at a lift, or when the doors of a train are open. Press **G** again to clear the path. On a platform, G can guide you back to an exit.

Try these starts after a native build.

```sh
build/harbour --station CEN --street --guide --weather 1
build/harbour --station CEN --exit J3 --guide
build/harbour --station SYP --exit A1 --guide
build/harbour --station SYP --exit A2 --guide
build/harbour --station SYP --exit A2 --directions "Central J3" --via-mtr
build/harbour --locate 'Sai Ying Pun A1'
build/harbour --station SYP --exit C --weather 1
build/harbour --station TSY --street --guide
build/harbour --station WAC --street --guide
build/harbour --station HOK --street --guide
build/harbour --station TST --exit C1 --waypoint "East Tsim Sha Tsui L3" --via-mtr
build/harbour --station ETS --exit L1 --waypoint "Tsim Sha Tsui A2" --via-mtr
```

## Walk between connected stations

The north and south pedestrian passages connect Tsim Sha Tsui and East Tsim Sha Tsui. Exit L opens directly onto the neighbouring concourse. The other connection is the stepped passage between Central and Hong Kong. Follow the bilingual signs in either direction. A trip between the connected stations uses the passage on foot. When changing trains, **G** guides you to the departing platform in the adjoining station. Choosing a particular exit in the city map instead gives a through walk to that exit.

The game compares the endpoints of indoor pedestrian paths in nearby station surveys. A connection needs a common position, including elevation, and compatible approach directions. The engine opens the two end walls, fits a single signed opening to the passage and hands walking support across the boundary. Where several aisles converge under the head of a stair, a level cross-aisle and one shared flight replace the overlapping approaches. Nearby platforms on separate floors remain independent.

The journey planner allows time for the walk before boarding, between trains and after alighting. It estimates that time from the position of each physical passage and the changes of level. The guide then follows the individual turns, lifts and stair landings in the two station plans.

## Replay a complete street-to-street walk

The [Sai Ying Pun input track](../tools/tracks/syp-a1-a2.txt) walks through A1, follows the passage beneath the street and climbs out at A2 in 31 seconds. It supplies movement, look and lens controls at 24 frames per second. The same 120 Hz collision simulation used during play determines every position. With the [film tools](../tools/film.py) and FFmpeg installed, run this from the project root.

```sh
mkdir -p shots
python3 tools/film.py --binary build/harbour --size 1920 1080 --fps 24 --trace \
  --track tools/tracks/syp-a1-a2.txt --hud shots/Harbour-Sai-Ying-Pun-A1-to-A2.mp4 \
  -- --quality 2 --scale 1 --station SYP --exit A1 --weather 1 --time 2 --shutter 95
```

At Central J3 the starting view follows the tactile paving into the stair opening. The survey also labels the bottom landing as an exit. That label sits several metres below the street. The stride test walks down at an angle and holds forward against the rail at two speeds to check that losing support there cannot lift the player to street level.

## From survey to walkable space

The entrance is selected from indoor openings in the [Lands Department maps](sources.md). A survey line supplies the doorway width and axis. The public floor polygon, approaching walkways and top of the closest descending flight resolve which way the entrance faces. Stairs, covered pavilions, drainage, handrails, tile finishes and nameplates are generated. A landing joins an offset flight to the door. Where the ground and the station surveys differ, a local apron takes up the height difference.

The street-level map destination considers unobstructed views of the lintel and opening, pavements, carriageways and distance to a connected platform. The game rehearses the approach using walking collision checks. Near the station, it cuts the public space out of solid building shells and street geometry. A moving, grid-aligned 96 m mask resolves two overlapping floor intervals per 25 cm cell. Door and stair volumes also cut through the street at the surveyed angle. Nearby people and vehicles have their own meshes.

### Sai Ying Pun

The [MTR district map](https://www.mtr.com.hk/archive/ch/services/maps/syp.pdf) distinguishes A1 and A2. Both can be selected in the station list, city map and floor plan. A1 starts in a gap in the pavement railings, facing the sign. Inside, the surveyed hall guides the position of two escalators, the stairs and the offset lift. The suspended signs, soffits and purple tile returns are reconstructed. A2 retains its separate street entrance. Use **I** to see how each entrance connects through the station.

Across the network, the clearance mask follows the grade down each stair so street paving cannot span the well. Where a station opening cuts through a building, the renderer also discards the corresponding solid facade as a visibility blocker. This keeps the street across from the exit visible from inside the hall.

The pedestrian renderer checks the elevation of station floors under each outdoor route. Where the route overlaps a street-level hall, the indoor paths supply the people in view. This prevents pedestrians carrying umbrellas through the A1 lift lobby at the elevation of the pavement. The station test probes the overlap at three points and checks that the pavement outside and a separate route overhead stay available.

For 23 stations the useful approach lies inside a podium, subway, terminal or elevated passage. `tools/access.py` matches the mapped door to the horizontal and vertical alignment of nearby pedestrian links. The packed file retains the source path ID and observed point where there is a match. The constructed landing follows the doorway axis. For Lo Wu, Lok Ma Chau, Po Lam and Racecourse there was no suitable matching public link. Their short approaches follow the inferred direction from the station opening. A start in a covered passage may have no continuous connection to a public street at its far end.

## Matching the entrances

Each exit can lead to more than one physical opening. The catalogue in `data/exits.txt` stores the station code, exit label, doorway index, crossing type, traversal grade, approach penalty, then the XYZ positions of the threshold and its outdoor spawn. Within a station, the first row is the default arrival. The address search, map pin, platform planner and browser launcher read the same catalogue. A shared door can serve two labels.

Sai Ying Pun has six public exit names. A1 and A2 share the station’s pedestrian network but have different entrance elevations. The public walkway and stair surveys take priority over a terrain sample at a steep façade. The building generator crops overlapping wall panels around the B1 and B3 openings. Exit C uses the surveyed hall, stairs and lift connections. Its three approaches share a reconstructed Bonham Road pavilion. The design follows [a street photograph of the entrance](https://commons.wikimedia.org/wiki/File:Entrance_and_exit_C_of_Sai_Ying_Pun_Station.JPG). The glass canopy, signs, panelling and rooftop details are generated geometry. The photograph is not part of the asset pack.

The map uses the data supplied for this project. Missing links across a landing are inferred where two sections meet at a measured level. `src/entry_links.hpp`, `src/portal_paths.hpp` and `tools/portal_grade.py` document the specific adjustments. The simulation makes no prediction of live closures or accessibility.

## Checks

`tests/arrivals.cpp` uses the station and tile selection rules for two streaming radii. It constructs the CPU collision data, picks an entrance and walks in increments of at most 10 cm to a departure pad. Mapped lift journeys are transitions between their endpoints. The check fails for a blocked spawn, missing path, stuck walker or route that loses floor support. The default-arrival test covers all 98 stations. A separate `exits_world` regression walks from each of 639 physical openings to a platform and back to the same outdoor start. They cover 594 distinct station and exit labels. The audit exercises collision along chosen paths. It cannot certify every view or an arbitrary path through a station.

```sh
cmake --build build --target harbour_arrivals harbour_transit harbour_exits harbour_entrance_strides harbour_door_to_door harbour_interchange
ctest --test-dir build -R 'arrivals|transit|exits|interchange' --output-on-failure
build/harbour_arrivals WAC
build/harbour_arrivals --fast WAC
build/harbour_exits SYP
build/harbour_entrance_strides --all
build/harbour_door_to_door --all
build/harbour_exits --all raw/exits.txt && cp raw/exits.txt data/exits.txt
```

The stride check repeats the two directions at 16 step lengths for each of the 594 names. The full [journey check](atlas.md) follows 594 station-to-station trips, including transfers.

The interchange check builds both stations and checks the actual walking surfaces and clearance through each passage. It walks 36 platform combinations through the individual openings and boards the selected trains. The six street-to-street walks include Tsim Sha Tsui C1 to East Tsim Sha Tsui L3 and the reverse. It also checks the L, L1, L3 and L4 approaches, including glass panels at stair turns.

To recompile the compact link records from the station and pedestrian packs, run `.venv/bin/python tools/access.py --verbose`. A route value of zero identifies an inferred landing.

Rebuild the catalogue whenever the station geometry, grade or approach logic changes. Grade 6 requires an entire round trip. A grade of 4 means the platform walk succeeded and the return walk still needs work. The catalogue is a generated runtime asset. Players can use it without the GIS sources.
