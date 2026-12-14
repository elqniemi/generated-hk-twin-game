# Ferry courses and shore access

The [Hong Kong Transport Department service directory](https://www.td.gov.hk/en/transport_in_hong_kong/public_transport/ferries/service_details/) identifies the operators, boarding locations and typical crossing times. The game uses representative sailing times. Departure times, gate hardware, berth manoeuvres and the passenger corridors are simulated.

| Operator and timetable | Central berth on Man Kwong Street | Opposite pier | Typical journey | Course source |
| --- | --- | --- | --- | --- |
| [Sun Ferry](https://www.sunferry.com.hk/en/route-and-fare/timetable) | Pier 5 | Cheung Chau, San Hing Praya Street | 35–40 minutes by fast ferry | [OSM 306649135](https://www.openstreetmap.org/way/306649135) |
| [Hong Kong & Kowloon Ferry](https://hkkf.com.hk/en/timetables/central-to-peng-chau/) | Pier 6, western berth | Peng Chau, Lo Peng Street | 25–30 minutes | [OSM 306649158](https://www.openstreetmap.org/way/306649158) |
| [Star Ferry](https://www.starferry.com.hk/en/service) | Pier 7 | Tsim Sha Tsui, Salisbury Road | About 9 minutes | [OSM 224759247](https://www.openstreetmap.org/way/224759247) |

## Position and direction

[The three course arrays](../src/ferry_courses.hpp) derive from the same [OpenStreetMap](https://www.openstreetmap.org/copyright) Hong Kong snapshot as the background marine traffic. Run `python3 tools/ferry_routes.py` from the repository root with the GIS environment and `raw/hong-kong-latest.osm.pbf`. The generator checks the source point counts before applying the approach edits. New source geometry needs another clearance pass. Course data carries the OpenStreetMap contributors’ ODbL attribution.

The simulation transforms the source ways into Hong Kong 1980 coordinates, in metres relative to 835000 E and 820000 N. Positive X points east and positive Z points south. The local waterline is 0.69 m above Hong Kong Principal Datum. The common course direction runs from Central to the other terminal. Chainage is distance in metres along the smoothed course. Scheduled inbound and outbound lanes separate in open water and meet at the same landing.

The two island services have up to 48 m of additional lateral separation in the shared section of the Western Fairway. The Cheung Chau final turn clears the breakwater. The Peng Chau approach joins the south face parallel to the pier. Both catamarans turn offshore and back along a straight section of the berth approach. The double-ended Star Ferry keeps its bow orientation while changing direction. The result is a game navigation model. It has no real-time navigation, traffic-control or tide data.

## Public landings

The berth axes come from the long edges of the following Lands Department building footprints in `blocks.hk`. The modelled hull centre sits outside each edge, leaving space for the actual deck width, fenders and a short boarding ramp. The offsets and the detailed landing structures are fitted geometry. The source does not identify an exact mooring position for each sailing.

| Terminal | Footprint | Forecourt connection |
| --- | --- | --- |
| Central 5 | 1103121045 | Western face to the quay |
| Cheung Chau | 1109182693 | Northern face to the waterfront |
| Central 6 | 1103121206 | Western face to the quay |
| Peng Chau | 1103046964 | Return around the eastern end toward Lo Peng Street |
| Central 7 | 1103121430 | Western face to the terminal ramp |
| Tsim Sha Tsui | 1108244376 | Inner face of the western arm through the terminal to the public forecourt |

[The pier approaches](../src/ferry_piers.hpp) share one mitred strip between physics and the visible deck. Public crossings use the quay datum and raised apron of the Central landmark. At Tsim Sha Tsui a passage cuts the lower storey of the U-shaped photographic shell at both mesh detail levels. Its upper deck, roof and original texture coordinates survive. Side rails and the pier end block passage into the water when a vessel is absent. The ship supplies the sliding doors and moving boarding bridge.

All six landings flare to meet the pavement on a grid sampled across the full width of the approach. At Pier 6 the landing continues 8.86 m to the first public paving. West of Pier 7, a 5.38 m transition connects the raised forecourt to public footpath 250016492. On Cheung Chau and Peng Chau, the rails and canopy end before the street, leaving room for the pavement to rise smoothly into the pier. The walker uses the same triangle diagonals and levels as the visible paving.

Walk between the [ticket readers](../src/ferry_gate.hpp) from either direction. The two glass leaves swing away from the approaching player. They stay open while the player is in the lane and for 1.24 seconds after they step clear. There is no payment or extra control. The readers are solid, and the overhead boards limit jumping. The [lit shelters](../src/ferry_cover.hpp) follow the rails through the bends and leave the long seaward sections open for a view of the vessel. Signs facing the street show the ferry destination. Signs facing the berth show the [exit street in Chinese](https://www.td.gov.hk/tc/transport_in_hong_kong/public_transport/ferries/service_details/index.html) and English.

The Pier 7 approach bends around the covered west stair 250019842. Its surveyed heel is outside the simplified seawall. A stone extension under that landing keeps the first riser at quay level, and the gallery has openings for the measured flights and the upper bridge. [Ambient pedestrian routes](../src/ferry_walks.hpp) pass around the new rails. These local variations apply only to the crowd. Map and routing data retain the original pedestrian survey.

The boarding walks face [procedural galleries](../src/ferry_terminal.hpp) aligned to the surveyed terminal walls. The glazed bays, louvres, lighting, finishes and signs are approximations. The open-water reflection setting keeps the landward street pattern out of the seaward windows. The information panels at Central 5 and 7 follow the octagonal service buildings 1103121501 and 1109346690.

## Walking through the Central clock arcade

Face the clock from the centre of the opposite pavement. Walk diagonally left along the pavement for about 8 m before crossing at the open end of the roadside railing. Walk straight through the left arch. Turn left inside the covered arcade, follow the signs to Pier 7 and turn right for the ticket readers and gangway. The stair beside the western end of the pier leads to the upper gallery. Turn towards the clock tower on that level for the covered bridge back over Man Yiu Street.

The [clock arcade](../src/skyline_arcade.hpp) keeps the measured position of the Pier 7 and 8 building, clock and dome. The lower colonnade, door openings and upper gallery replace the solid walls of a photographic city model. The [public walks](../src/ferry_arcade.hpp) retain the two measured lower doorways, 250019634 and 250019882, and connect the west and east stairs, 250019842 and 250019843, to footbridge 290065356. Its city-side stair 250019633 returns to street path 250011887. The street mesh omits the duplicate [western](https://www.openstreetmap.org/way/1481059303) and [eastern](https://www.openstreetmap.org/way/1481059305) overpass surfaces that crossed the lower level at head height.

The [Film Promotion and Facilitation Section's photographs](https://fpf.ccidahk.gov.hk/en/location/detail.php?id=147) show how the present pier evokes the 1912 design. A [night view from the harbour](https://commons.wikimedia.org/wiki/File:Central_Star_Ferry_Pier_Night.jpg) and a [street-side photograph](https://ak-d.tripcdn.com/images/1mi61224x98mokb6jFCF0.jpg?proc=source%2Ftrip) guided the sash windows, canopy, dentils, ironwork and clock faces. The four illuminated dials follow scene time. The [lighting shader](../data/shaders/city_lights.glsl) estimates the overlapping light from the cornice and canopy on the plaster. It uses no additional dynamic light slots.

The [upper deck plan in Annex B](https://www.hfc.org.hk/filemanager/files/TFHK_05_2023.pdf#page=9), [Star Ferry exhibition spaces](https://www.starferry.com.hk/en/leasing) and [franchise photographs](https://www.hfc.org.hk/filemanager/files/SF%20Franchise%20Extension%20on%2020180305%20%28final%29_upload.pdf#page=12) informed the [gallery](../src/skyline_arcade_shops.hpp). Its counters, illustrated cases and signs are visual approximations. The concessions do not model a current tenant list or separate enterable shops. The photographs serve as references only. The gallery shares the city's product atlas and omits the individual packages beyond 110 m.

Use `--ground -343.4012 3656.0453 .39318 .207 --weather 5 --fov 42 --time 17` for the whole tower from Man Kwong Street. The oblique view at `--at -364.9698 18.9 3647.5443 .89337 -.101 --drone --weather 5 --fov 43 --time 17` shows the projecting glass roof and the harbour. The `harbour_skyline` test checks the mast bounds, dial animation, canopy clearance, glazing indices and the detail budget for the shopfronts.

Run `harbour_ferry_piers` to check the six docked hull poses and boarding gaps, sweep the separated courses against the terrain, probe both sides and the centre of each walking lane and boarding bridge against all detail levels of the pier and terminal, and walk between the city pavement and the gate in both directions. The test crosses all six landings along five tracks in each direction and checks every 5 cm of travel for abrupt changes of more than 3 cm. It checks the swing direction, approach at low frame rates, lingering, turning back, jumping, and reader clearance. `harbour_ferry` covers scheduled travel, boarding and the return trip.
