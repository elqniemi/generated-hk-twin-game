# Central–Mid-Levels Escalator and Walkway System

Choose **Mid-Levels** in the building finder with **L** and search for `escalator`. The selected direction sets the starting point. Uphill starts above Queen’s Road Central facing the first inclined moving walkway. Downhill starts on the Conduit Road approach looking toward Robinson Road.

Walk between the handrails and release the movement keys. Each drive carries the player as far as its exit plate. Keep walking to climb faster or pass another passenger on the left. The handrails are solid. Walk across the fixed landing to board the next machine. At Staunton, Elgin and Mosque Street, cross the real street to continue. Follow the return at Shelley Street to get from 14E to 15E. There is a second, oppositely directed escalator where the Hollywood Road footbridge meets Shelley Street.

## Service

The **Mid-Levels** setting in the Escape menu cycles between **Auto**, **Uphill**, **Downhill** and **Closed**. Auto uses the civil clock in Hong Kong, regardless of the weather or scene time. The [Transport Department operating hours](https://www.td.gov.hk/en/transport_in_hong_kong/pedestrians/hillside_escalator/index.html) give this schedule.

| Hong Kong time | Main line |
| --- | --- |
| 00:00–06:00 | Stopped |
| 06:00–10:00 | Downhill toward Central |
| 10:00–00:00 | Uphill toward Mid-Levels |

The two Hollywood Road machines run in opposite directions during service. A pending stop or reversal waits until the player steps off. In Closed mode the chain is stationary and the treads remain walkable for exploration. The game does not model maintenance outages or access gates.

For a reproducible native launch, use `--place mid-levels --escalator up` or `--place mid-levels --escalator down`. The other values are `auto` and `off`. The equivalent browser links end in `?place=mid-levels&escalator=up` and `?place=mid-levels&escalator=down`.

| View | X | Y at feet | Z | Yaw | Pitch | Walking layer |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 5T toward Wellington Street | -997.84650 | 11.84900 | 3921.46948 | -2.39299 | -0.08 | -3 |
| 23E toward Robinson Road | -1427.99219 | 136.97299 | 4425.12158 | 0.49152 | -0.12 | -3 |

Use the named launch to enter the correct layer. The native `--at` camera is useful for stills. For example, `--at -1363.438 97.406 4303.041 -1.867 .261 --escalator up --weather 5` looks up 19E in rain.

## Reconstruction

The [Transport Department service list](https://www.td.gov.hk/filemanager/en/content_393/Routine_maintenance_schedule_escalator_12_2026_en.pdf#page=2) identifies the three travelators 5T–7T and sixteen escalators 8E–23E. The [EMSD route diagram, figure 4](https://www.emsd.gov.hk/filemanager/conferencepaper/en/upload/61/cnfrnc-paper-20150705-09-3.pdf#page=4) provides a cross-check on the footbridges and turns. The runtime reads the Lands Department 3D Pedestrian Network records already packed in `data/paths.hk`. The two directional survey lines for a single timed drive are combined. At Hollywood Road the two installed units have separate OpenStreetMap centreline records [8E](https://www.openstreetmap.org/way/817778719) and [9E](https://www.openstreetmap.org/way/817778721).

The lateral positions, measured deck heights and street connections constrain the reconstruction. Pavement heights and level comb plates replace incompatible spot heights where the source graph would run through the local terrain. The physical travel speed, exact equipment profiles, side clearances, canopy framing, bilingual signs, landing finishes and passenger traffic are procedural estimates. No new high-resolution imagery or separate browser model is required.

The inclined belts use hinged pallets. Stair risers open progressively after the flat entry and close before the discharge plate. A shared chain clock drives the visible steps, handrail joints, passenger feet and standing player. Standing movement uses local distances to avoid accumulating floating-point errors in world coordinates. Outside the nearby camera range, only the stationary housing, deck and roof remain active in the scene.

## Verification

Build `harbour_hillside`, `harbour_hillside_clock` and `harbour_walkway`, then run `ctest --test-dir build --output-on-failure -R '^(hillside|hillside_clock|walkway)$'`. The tests use the real pedestrian tiles, surveyed structures, collision rules and movement controller. They cover complete two-way journeys, individual boarding and exit, walkway side clearance, stopped service, walking past passengers, timetable overrides, and both finder launches.
