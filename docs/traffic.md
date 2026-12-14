# Road traffic and crossings

The same vehicle passes at the same time for a given seed, whether a player approached on foot, flew over the block or returned from a train. The traffic model has no replay files or vehicle state to save between tiles. Each active circuit has a small piecewise acceleration, cruise, braking and dwell schedule, sampled on the game thread by the audio and graphics systems. The meshes, brake lamps, turn signals, steering, wheel rotation and reflected light pools use that state.

## Data

* © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright), [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/). The Hong Kong extract, including road direction, width and lane tags, is obtained through [Geofabrik](https://download.geofabrik.de/asia/china/hong-kong.html).
* [Pavement polygons](https://data.gov.hk/en-data/dataset/hk-hyd-csdi-pavement-polygon) come from the Highways Department, Government of the Hong Kong Special Administrative Region.
* [Traffic Aids Drawings v2](https://data.gov.hk/en-data/dataset/hk-td-tis_16-traffic-aids-drawings-v2) come from the Transport Department, Government of the Hong Kong Special Administrative Region. The [Transport Planning and Design Manual, volume 3, section 5.3.2](https://www.td.gov.hk/filemanager/en/content_5055/V3_11_2025.pdf#page=507) describes RM1011 and RM1012. Retain the [geographic data notices](sources.md) with copies.

The generator starts with short directed OSM circuits, omitting tunnels and bridges. It samples the left-driving lane every 1.65 m or less and compares 25 possible lateral positions to the carriageway and pavement survey. The centre moves up to three metres if necessary. A median penalty discourages crossing a raised island. The correction is smoothed along the loop, and the final packed coordinates are checked separately.

The second check uses the same 512 × 512 pavement grid per 160 m tile as the player. A sample at the vehicle centre and four points near the ends of each body check for raised pavements and sufficient headroom under the fitted flyovers. A bus also needs survey coverage at 72% or more of the centre samples. On the packaged edition the check covers 1,016,705 positions on 2,429 circuits. The largest body that fits determines which vehicles can run. Circuits without clearance for a car remain empty. This is a finite test of approximate shapes. Missing surveys, gaps between samples, mirrors, corner cutting and intersections between moving cars remain limitations.

The path compiler associates transverse single stop lines with nearby lights, independent double stop lines with short stationary holds, and some groups of painted crossing stripes with a nearby signal where no stop line is drawn. The graphics and traffic share a simulated 54-second two-direction cycle. Lamp directions, vehicle classes, following gaps and the service period are estimates. The buses on these ambient circuits have decorative headsigns. [Scheduled trams, Light Rail and buses](surface_transit.md) use a separate directional feed, reserve space in the same scene and support passenger and driver controls. Bus flags use the [observed route and stop data](streets.md). Traffic does not model live departures, current street closures, lane restrictions or right of way. Nearby vehicles are prevented from drawing over each other where possible. The [driving simulation](driving.md) resolves impacts with player vehicles.

## Build and verification

Run the road importer, street survey and [flyover compiler](streets.md#flyover-joins-and-clearance) first. The offline clients only need the small packs. Rebuilding the road data also uses NetworkX, NumPy, Shapely, SciPy, pyogrio, GeoPandas and OpenCV, plus the native C++ build dependencies.

```sh
.venv/bin/python tools/traffic.py
cmake --build build --parallel 4 --target harbour_traffic harbour_clearance harbour_mobility harbour_sound_world
ctest --test-dir build -R '^(traffic|clearance|mobility|sound_world)$' --output-on-failure
```

The intermediate OSM circuits and optional local cache are in `raw/motion`. The client reads `traffic.hk`, `traffic_controls.hk` and `vehicles.hk`. The last is one allowed body class per circuit. The clearance test reads all published trajectories and verifies the entire class table. The timing test analytically finds crossings by bisection, tests both the lead and trailing vehicle across three world seeds and checks that motion never reverses or jumps at loop boundaries. The verification includes the staged lighting phase for the Mong Kok sound walk.
