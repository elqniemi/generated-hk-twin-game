# Ground and public routes

The offline fit leaves the original terrain and the measured positions of roads, bridges and public paths available for comparison. It adds a compressed grade pack to the world files. All distances below use metres on the Hong Kong 1980 grid, relative to 835000 E, 820000 N. Positive X points east and positive Z points south.

## Producing a release

From the repository root, build the native `harbour_grade_fit` target with tests enabled, then run `build/harbour_grade_fit data/grade.hk`. This uses the packed world, the checked sparse hill controls in `tools/hill_recovery.bin` and the same route profiles and contact rules as the game. It needs no graphics context or GIS environment. The fitter writes a temporary file before replacing the output. The browser, Linux and Windows builds use the same result.

The optional GIS step `python3 tools/hill_recovery.py` regenerates the source controls on a matching survey release. It reads the 5 m terrain model, the resampled bare-earth mesh, the graded source, road mask, road and rail vectors, packed structures, building outlines, paths, habitat and the signed road corrections in the current grade release. Run it with the terrain toolchain including NumPy, OpenCV and SciPy. It ignores the existing hill and trail layers. Each little-endian record stores two signed 16-bit grid coordinates followed by a 16-bit replacement height in centimetres and the expected source height in decimetres. A stale height, changed transport corridor or unexpected landing tie stops the native fitter.

Use `python3 tools/nature.py --routes` to replace only the trail membership table from the matching OpenStreetMap PBF snapshot. MacLehose, Hong Kong, Wilson and Lantau stage membership can overlap. A classified route also supplies a fallback for previously unmarked footways and tracks. Explicit surface tags keep precedence.

The low coastal approach to the Shek O catchwater uses [stairway 406191507](https://www.openstreetmap.org/way/406191507), [footway 1307021992](https://www.openstreetmap.org/way/1307021992) and the [short link at the top](https://www.openstreetmap.org/way/658206232). The catchwater path is over 44 m above the lower landing. A full habitat bake includes these connections. To upgrade an older release, run `python3 tools/nature.py --shek-o` before the optional GIS step. The three 3D pedestrian network lines 270009494, 270009495 and 270014463 constrain the tight bends and village junction.

## How the fit works

1. Preserve all supporting corners at surveyed landings, station entrances, quay cuts, vehicle and rail ties, low overpasses, tunnel approaches and occupied eaves. Form a weighted cross-section of each at-grade road. Nearby sections vote together at bends and junctions. Relax on the six adjacent edges of the terrain lattice, then round the displacement to two-centimetre units.
2. Recover the public street under Queensway Plaza, where the terrain source represented the covered interchange as water. Fit short benches to the adjoining 3D pedestrian observations and retain the working bus lanes. The platform and the pedestrian approach use separate elevations.
3. At rural paths, require a visible break in the processed terrain and independent evidence from the older terrain model and the newer bare-earth survey. Limit the correction to connected outlier patches, taper at the edge and check the new slope against every neighbouring edge. Roads, rail, urban structures, other buildings and Lugard Road stay protected. The two Shek O catchwater bridges and the small group of utility buildings on the Violet Hill approach have matching height controls in both surveys and the outdoor pedestrian network. These are the only exceptions around occupied sites. The short bridges keep their plan and surveyed endpoints. Their deck profiles interpolate between abutments where intermediate points dip below the channel crossing.
4. Subdivide the 5 m triangular lattice into a 2.5 m surface. Hold protected faces exact and limit the curvature of adjoining faces. Fit a transverse walking bench across each mapped path using barycentric samples from those same triangles. Separate centreline constraints retain the longitudinal relief. Regular stair runs use level treads with a variable going, short landings and closed sides. The rendered contact polygons also carry the walker.
5. On the final packed ground, test candidate support shafts and caps against the swept widths and vertical clearance of mapped roads, vehicles, trains, footways, buildings, existing supports and pedestrian structures. A bearing can move along the deck or use an offset post where a straight shaft would obstruct the space below. Leave a bay open when no candidate fits. Collision uses the same accepted support records.

## Streaming and verification

The runtime caches 512 source pages and 1,024 small surface patches. Only affected resident rural pages allocate an absolute correction array. The near terrain and the distant 20 m samples share the corrected datum. The outer edges of coarse tiles retain the full fine spacing. A road or path polygon is clipped to the actual refined triangles under it. A one-sample halo keeps normals continuous at patch boundaries.

The current rural release restores 10,365 control points in 283 tiles, including 12 corners of four surveyed bridge landings. Of these, 647 points also occur in the distant landscape. Some steep transitions remain where the two source elevation models disagree, where a route meets occupied urban terrain, or where the transport profile has higher confidence than the terrain.

Use the following native checks after rebuilding a pack.

- `harbour_road_surface` checks the street grade, lateral folds, surface clipping and interchange controls.
- `harbour_trail_grade` checks the rural source controls, matching contour levels, tile seams, tread contacts, route coverage and 14.3 million road centre and edge samples against the road-only profile. The trail centre change compares against the recovered relief immediately before the crossfall fit.
- `harbour_walkway --all` walks the Shek O spans, stair and subway landings, underpasses and station approaches.
- `harbour_bridge_clearance` checks the accepted supports and measured deck contacts.
- `harbour_driving --all`, `harbour_exits --all`, `harbour_surface_driver --all` and `harbour_road_tunnels --routes` exercise the operational grade constraints.
