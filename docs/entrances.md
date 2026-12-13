# Walking into the MTR

Open **M**, select a station, then press **Shift+Enter** for its entrance. Press **G** to see a route to a departure platform. Markers are depth-tested against the scene, so a transfer that doubles back below a concourse disappears behind the floor. The distance shown follows the turns, stairs and lift segments. Press **E** at a lift, or when the doors of a train are open. Press **G** again to clear the path. On a platform, G can guide you back to an exit.

Try these starts after a native build.

```sh
build/harbour --station CEN --street --guide --weather 1
build/harbour --station TSY --street --guide
build/harbour --station WAC --street --guide
build/harbour --station HOK --street --guide
```

## From survey to walkable space

The entrance is selected from indoor openings in the [Lands Department maps](sources.md). A survey line supplies the doorway width and axis. The public floor polygon, approaching walkways and top of the closest descending flight resolve which way the entrance faces. Stairs, covered pavilions, drainage, handrails, tile finishes and nameplates are generated. A landing joins an offset flight to the door. Where the ground and the station surveys differ, a local apron takes up the height difference.

The street-level map destination considers unobstructed views of the lintel and opening, pavements, carriageways and distance to a connected platform. The game rehearses the approach using walking collision checks. Near the station, it cuts the public space out of solid building shells and street geometry. A moving, grid-aligned 96 m mask resolves two overlapping floor intervals per 25 cm cell. Door and stair volumes also cut through the street at the surveyed angle. Nearby people and vehicles have their own meshes.

For 23 stations the useful approach lies inside a podium, subway, terminal or elevated passage. `tools/access.py` matches the mapped door to the horizontal and vertical alignment of nearby pedestrian links. The packed file retains the source path ID and observed point where there is a match. The constructed landing follows the doorway axis. For Lo Wu, Lok Ma Chau, Po Lam and Racecourse there was no suitable matching public link. Their short approaches follow the inferred direction from the station opening. A start in a covered passage may have no continuous connection to a public street at its far end.

## Checks

`tests/arrivals.cpp` uses the station and tile selection rules for two streaming radii. It constructs the CPU collision data, picks an entrance and walks in increments of at most 10 cm to a departure pad. Mapped lift journeys are transitions between their endpoints. The check fails for a blocked spawn, missing path, stuck walker or route that loses floor support. The tests cover the single selected arrival at each of the 98 stations. They do not prove every additional doorway, live accessibility, suitability for a mobility aid, or the absence of all visual obstructions. This is a simulation.

```sh
cmake --build build --target harbour_arrivals harbour_transit
ctest --test-dir build -R 'arrivals|transit' --output-on-failure
build/harbour_arrivals WAC
build/harbour_arrivals --fast WAC
```

To recompile the compact link records from the station and pedestrian packs, run `.venv/bin/python tools/access.py --verbose`. A route value of zero identifies an inferred landing.
