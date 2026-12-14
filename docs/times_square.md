# Times Square · 時代廣場

Start on the pavement across Russell Street in Causeway Bay. The clock stands on the left of the glazed arch, with the Lane Crawford frontage on the right. To enter the mall, walk across the patterned forecourt to the doors between the two round columns and press **E**.

```sh
./play --place times-square --quality 3 --weather 2
```

## Survey and photographs

The [Russell Street frontage](../src/times_square.hpp) follows building 1103118087 in the [world data](sources.md). The straight edge beneath the central arch measures 31.14 m. It sets the scale and orientation for the projecting shop windows, the west corner and the clock on the smaller footprint 1103127916. The geometry was checked against [Lands Department 3D-BIT00](https://portal.csdi.gov.hk/geoportal/?datasetId=landsd_rcd_1637306559892_42396&lang=en) sheet `11-SW-15B`, especially parts `B367981548502062C0`, `B36798154850206013` and `B36873155380106011`. See the [map data credits and terms](landmarks.md#data-sources-and-terms).

* The [street corner view](https://you.ctrip.com/sight/hongkong38/136007775.html) and [night photographs](https://touch.travel.qunar.com/comment/10159253123?bd_source=360gongge) show the dark glazed tower above the eastern shop, the vertical 時代廣場 lettering and the sign over the screen.
* [Wong & Ouyang's project photographs](https://www.wobse.com/zh-hans/projects/commercial/Commercial_123/) show the medallion and the second screen on the angled wall. An [October 2021 photograph of the empty square](https://www.wenweipo.com/a/202110/12/AP616589fee4b08d3407dfb37a.html) shows the circular paving inlays, column wraps, lit soffits and flanking escalators.
* [Wen Wei Po](https://www.wenweipo.com/a/202108/23/AP61237836e4b08d3407d5fa88.html) and [Coconuts Hong Kong](https://coconuts.co/hongkong/lifestyle/times-squares-iconic-clock-has-been-replaced-by-a-rotating-orb-of-concentric-circles/) document the 2021 replacement of the old clock. A [close-up of the new display](https://unsplash.com/es/fotos/un-gran-reloj-en-el-costado-de-un-edificio-BmQqIskiufk) shows the Roman dial on the bevel and the rings above it.

The photographs served as visual references only. The game draws its own moving displays, including the Harbour sailboat. The clock starts at 10:10 and advances with simulation time. The sculpture, lighting, shop interiors and façade details are approximations. The exterior escalators are scenery. The lobby connects to the game's indoor floor system.

## Verification

With native tests enabled, run the [Times Square test](../tests/times_square.cpp) from the project root.

```sh
cmake --build build --target harbour_times_square
ctest --test-dir build -R '^times_square$' --output-on-failure
```

It checks the four quality presets, panel seams, sign glyphs, clock movement, pavement start, nearby collisions and a round trip through the lobby.
