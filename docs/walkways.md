# Public walkways and station approaches

The offline structures pack supplies XYZ centre lines for pedestrian decks, subways and their approaches. The pack still uses its original feature IDs, widths by feature type and external endpoint flags. All additions are generated locally in the same order on desktop and WebAssembly. Guard patterns, finishes, brackets, lamps and warning strips are inferred details.

## Rebuild the pedestrian survey

After preparing the GIS sources and generating `raw/bare.npy` with `tools/grade.py`, run `.venv/bin/python tools/structures.py` from the project root. Run `.venv/bin/python tools/routes.py` afterwards so that directions use the same structure types.

The generator uses `grade.clean(..., survey=True)` to measure the difference between the ground and the surveyed route before applying the local corrections for station entrances, tram tracks and urban streets. This keeps the classification of an approach independent of later pavement smoothing. At runtime the engine fits the resulting stairs and tunnel clearances to the finished terrain. The intermediate survey grid is computed in memory.

## How a crossing is assembled

The first detailed tile builds the shared index in `src/walkway.hpp`. A long way can start in a different tile from its stair, so each strip is indexed along its entire length with a neighbour margin. Only the tile containing its midpoint draws it. The original source feature remains in `Passages::edges`. Rendering and movement share the resolved strips.

* A flight approaching a turn has a short level landing. The adjoining deck width and approach angle determine where the steps start. The available run limits the setback on steep, short flights. Exposed ends close to the terrain sit on the pavement, with room for a level warning tile before the first riser. Nearly coincident end vertices keep the actual entrance flag. Two arms can share a raised kerb, and a descending subway can start on the paving even when its first survey vertex lies below it.
* Overlapping walking planes have one visible owner. Inclined clipping volumes cut the deck and soffit back from stair treads. A bevel closes the outside of a turn. A tightly stacked upper return can shelter the approach below it. Where a deep concrete section would reduce headroom, a shallow steel tray follows the underside of each tread and riser. The clearance test uses the lowest tread across the head footprint. The two sides of a tight switchback can move independently towards the walking line. On the narrow side a flush glass guard takes the place of a projecting grip.
* Each side of a span is intersected with its neighbours in plan **and elevation** before fitting rails, glazing, posts, fascia or tube walls. The surviving solid runs supply the collision segments. The projecting handgrip, steel brackets, close balusters and curb follow the grade. A pedestrian can pass through an open bay and cannot step through its adjacent handrail.
* Ground approach strips also trim individual street fence and planter panels. Fences beneath a high bridge remain continuous. Low street fixtures are kept away from the same access space.
* A bridge entering a podium uses local wall cuts along the route. The walker still checks the building footprint and can cross its edge only at the fitted height and width. Neighbouring tiles supply large podiums whose walls reach the stair. A short ground apron can carry the opening across a facade when the stair ends just inside it. When the landing turns into a street link the cut follows its measured vertices at pavement level for up to 8.5 metres. A passing street pedestrian cannot use the opening to walk through the building at another level.

Some straight approaches have several survey vertices within one footstep. If seating the end makes that first segment steeper than a one-to-one slope, the index spreads the change in height along the straight run. It stops at a corner, landing, change of grade direction or side connection.

## Public subways

`tools/structures.py` follows a subway past the last explicitly tagged underground segment when an ordinary footway starts at that same buried vertex and climbs continuously to the pavement. The generator retains these approaches as ramps or stairs. The walking graph carries the same level and type information, so route markers descend with the walker.

`src/subway_clearance.hpp` measures cover across the full width of a tunnel, including bends in the terrain between the two survey endpoints. At crossings with a pedestrian bridge, it also measures headroom beneath the bridge deck. The tiled roof is 2.50 m above the walking surface. Where the roof needs more cover the engine lowers connected landings together. It reserves 11 cm above the roof and spreads the change of grade along the approaches. The fixed pavement ends and station thresholds limit that adjustment.

Some underpasses are surveyed as a straight line between two pavements at almost the same height. The engine intersects their footprints with the road geometry and fits a buried span between the approaches. The stair treads, collision surfaces and directions use this fitted profile. At low-lying landings the renderer cuts the harbour plane inside the tunnel without opening the road above it.

## Elevated approaches

Tram and Light Rail approaches use the running paths in the [surface transit feed](surface_transit.md). The index sets back the track-facing edge of a parallel stair and lifts a crossing deck to clear the contact wire. The change follows the connected joints into the approach. At Town Centre and On Ting, some surveyed stair returns overlap the track centreline. Their fitted stair and landing vertices move together onto the adjacent pavement. The Tuen Mun station approach starts its descent earlier and the head of the On Ting escalator stays fixed. Ground-level crossings at Shan King retain paving with an opening through the guardrails. The mesh and pedestrian movement share the fitted geometry.

The shared index fits headroom once, after it has resolved the landing widths. Where a pair of overlapping runs lacks standing room, it can redistribute up to two risers of height at an interior bend, or raise a turn by up to three risers above a fixed pavement. When a stair winds back above its own approach with 0.95 to 1.45 metres between floors, the solver can move each of the tight turns by three risers. It treats a 10 cm rise as a separate step on these turns. A flat landing moves as a unit. The fit keeps every horizontal survey coordinate, the seated endpoints and the heights at branches and connections to other ways. It preserves the direction of each slope and leaves a low ceiling solid if the available rise is insufficient. Neither the source features nor the pack change.

A staircase can also lead up through the roof of a low building. The well opens only the part of the roof that crosses the walking volume. The incoming steps and the final full-height tread define the two ends of the well. Where a facade runs along a flight, a thin cut on the actual wall plane removes the remaining masonry between the wider stepped openings. The entrance frame, overhead light and concrete returns are omitted where they would interfere with another path.

A second source of obstructions is the street pack. A short profiled pedestrian way can end with its parapets and slab across a surveyed stair mouth. The last part of the grade is fitted back to the pavement when the end and the doorway coincide in plan and the slab ends above the landing. The pedestrian mesh and the road support calculation use the same end points, step heights and side guards. The nearby vehicle lanes keep their original profile. Sham Mong Road is an example of a connection that needs this correction.

## Station transitions

The station owns the floor of a covered connector. Its sides can open at a measured indoor branch or a crossing with a supported exterior route. The same bay decisions drive the glass panels, side rails and collision. A side route that reaches the last corner also removes the terminal post from the tactile approach. The threshold uses level end treads and solid risers for a step run, or a continuous slab for a shallow apron. A measured approach or short turn to the nearest indoor node can interrupt the handrail and lift a jamb above head level. Long, wide station stairs have two intermediate handrails, with a clear lane down the centre.

Some entrance point labels are offset into the concourse from their measured opening. When a matching surveyed door already exists and an inferred staircase would cross a through path on the same level, only the surveyed entrance receives the stair. This removes duplicate stairs at Tseung Kwan O B1 and B2 while preserving both exit names.

`arrival::openings` chooses active access records for both the station and the walkway index. During indexing it uses `Threshold::linkBase`, which avoids asking for the same index while it is being constructed.

## Movement

A walker can acquire a deck at a landing or from a connected surface. Finite footprints prevent invisible support beyond a stair mouth. The tread height and count used for pedestrian flight meshes also supply foot support. A walker leaving a low exterior end along its pavement apron can return to street mode even if another road or stair overlaps the apron. The foot stays on the top of the paving or adjoining low landing.

The camera eases over the nosing. Long movement deltas are split into short checks and rolled back on collision so that the normal wall slide can retry each axis. A low underside stops the walker while a clear street beneath a span remains usable. The same test limits jumping and standing up after crouching. Internal station flights stop lateral movement at the grip, except at cut-outs for a through route or a street apron. Away from the shared landings the stair support follows the pitch of the modelled interior steps. Ambiguous overlapping routes keep the height selected by the station floor logic.

On a tightly folded steel stair, the player looks ahead for the underside of the return flight and ducks until the head has cleared it. The check keeps a minimum eye height of 1.13 m plus the normal head clearance and only engages when the player is on foot and grounded. A lower passage still stops movement. The renderer also keeps the raised stair in the building cutout so treads stay visible when the approach passes through a podium, as at Exchange Square.

## Native checks

Run the CPU regression from the project root. It loads actual detailed tiles, including street survey, buildings, passage meshes and collision. It inspects triangles and boxes at torso and head height, tests the street fence opening and checks both open and closed station glass bays. It walks the stairs, ramps and landings in both directions. The Exchange Square check probes a wall beside the treads at ankle, torso and head height. The waterfront stair test checks the roof and the building below the steps. At Sham Mong Road the test first reproduces the obstruction in the unadjusted street mesh. It then verifies the opening and walks the tower approach and the refitted public footway in each direction. The optional `--all` pass checks every doorway against the exterior walkway and street fence meshes, compares station panel clearance to movement, and checks intermediate handrails, isolated flight edges and tread heights. The normal arrival test checks all selected departures. The additional exit inventory rehearses every generated entrance.

```sh
cmake -S . -B build-walk87 -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS_RELEASE="-O1 -DNDEBUG"
cmake --build build-walk87 --parallel 2 --target harbour harbour_walkway harbour_arrivals harbour_exits harbour_fitout harbour_transit harbour_street harbour_streetscape
build-walk87/harbour_walkway --all
mkdir -p shots
build-walk87/harbour_walkway --survey shots/walkway-survey.tsv
build-walk87/harbour_arrivals
build-walk87/harbour_exits --all
ctest --test-dir build-walk87 --output-on-failure -R '^(fitout|transit|street|streetscape)$'
```

## Outdoor inventory

The optional `--survey` run reports coverage separately from the required regressions. It accepts a tab-separated output path. Without a path it prints only the totals. A successful exit means the inventory ran to completion. The individual rows give the feature ID, direction results, final position and movement layer. The command keeps a rolling three by three group of tiles with road profiles, pedestrian mesh, survey, banks and buildings. Station interiors are tested separately.

The inventory includes stairs, ramps and escalators with a flagged exterior endpoint within 1.1 metres of terrain. It requires a horizontal run of 3.2 metres or more, at least 0.81 metres of height change and no segment steeper than 1.12 times its horizontal length plus 7 centimetres. The walker starts 91 centimetres outside the entrance. Where that straight extension lands in a solid footprint, the row is marked `toe` and starts at the entrance itself.

Each move covers at most 11.3 centimetres. A departure must reach the far landing on its intended bridge or subway layer. A return must reach the original level and a street start must return to street mode. `blocked` means a movement check failed. `grade` means the walker departed from the survey height by more than 1.46 metres while following the line. `landing` records a final level or layer mismatch. For example, another road bridge can overlap the starting pavement. This diagnostic follows the measured line without steering around obstacles.

The native replay includes 2,807 routes, of which 481 approach subways. Against the original survey it reaches 2,736 far landings and completes 2,735 round trips. Of the 2,751 pavement starts, 2,680 return to the street. Of the 56 stair-foot starts, 55 return to the foot.

The original survey predates the fitted road underpasses and adjusted rail crossings. The replay records 66 differences in grade, landing or alignment against those coordinates. It then tests the built path separately, using the same walking controls in both directions. All 66 complete this second round trip. The tab-separated rows and totals above retain the original survey results.

Six other encounters still block movement, five on departure and one on return. They involve overlapping flights or approaches with insufficient headroom. The affected feature IDs are 180027535, 180026299, 180026770, 210020521, 210023557 and 210023467.

The fixed regressions include a probe of the folded underside on both sides of successive nosings, a crossing of a 14-centimetre approach segment in a single footfall and seven routes that require a change of stance in motion.

The required subway checks walk the two Nathan Road escalators and the tunnel junction under Salisbury Road, then cross the same area at street level. They test the stair east of East Tsim Sha Tsui and four guided road crossings around Yuen Long in both the street and subway layers. The extended run also walks the isolated two-ended underpasses in the rest of the city.

## Visual checks

The reference views use seed 852, High, time 42, clear weather, a 1120 by 700 frame and one sample. Each command uses a fixed camera so the same crossing can be checked after a change.

```sh
mkdir -p shots
capture_walkway() {
  local name=$1
  shift
  LP_NUM_THREADS=3 SDL_AUDIODRIVER=dummy xvfb-run -a build-walk87/harbour --seed 852 --quality 2 --time 42 --weather 1 --samples 1 --size 1120 700 --mute --no-hud "$@" --capture "shots/walkway-$name.png"
}
capture_walkway ferry --at 189.69 8.55 442.1 3.042 .18 --drone
capture_walkway ferry-down --at 190.46 10.46 449.83 -.099 -.42 --drone
capture_walkway lung --at -536 10.02 3873.21 -2.584 .06 --drone
capture_walkway queens --at -217.05 10.44 4382.46 2.072 .21 --drone
capture_walkway harbour --ground 743.71 4270.1 3.07 .17
capture_walkway fence --ground 5138.72 -1607.19 -.18 .083
capture_walkway kob --at 5087.37 10.1 -618.7 -.093 -.18 --drone
capture_walkway kwh --ground -3423.2 -4844.01 -1.54 .14
capture_walkway exchange --ground -628.90 3869.12 -.294 .113
capture_walkway ngong --at -23242.01 10.221 3204.13 .53 .15 --drone
capture_walkway shammong --ground -511.29 -130.26 -3.121 .14
capture_walkway clocktower --ground 495.93 2813.42 2.81 .166
capture_walkway clocktower-down --at 501.41 10.501 2829.025 -.344 -.38 --drone
capture_walkway fan --ground -2688.031 -19230.559 -2.403 .19
capture_walkway tko-c --ground 9822.033 1269.986 -.352 .16
capture_walkway tko --at 9740.35 6.95 1303.74 2.785 -.18 --layer TKO
capture_walkway nathan --ground 792.5 2635.8 3.04 -.06
capture_walkway yuen-long --ground -12549.5 -14381.25 1.52 -.035
capture_walkway yuen-long-underpass --at -12522.1 3.93 -14389.6 -.03 -.07
capture_walkway ets-l4 --at 745.507 -4.470 2579.088 -2.652 .004 --layer ETS
capture_walkway ets-transfer --at 796.52 -4.5 2591.44 -.055 -.01 --layer ETS
capture_walkway tst-transfer --at 838.53 -4.5 2437.55 1.49 -.04 --layer TST
capture_walkway hok-transfer --at -674.74 -9.87 4003.56 2.405 .16 --layer HOK
```

## Limits

The source is a route survey. A centre line alone cannot recover every switchback, building interior, escalator direction, lift shaft or support location. The walking tests exercise representative geometry and actual station routes. A survey with superimposed flights and too little vertical separation can still leave an impassable return. The renderer selects up to 24 nearby openings, so dense clusters of overlapping walls and roofs can exhaust the local opening list. Lift traversal and station routing retain their existing mechanisms. Street furniture clearance is local to the approach. Decorative fencing away from entrances keeps its existing collision behaviour.
