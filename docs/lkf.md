# Central · Lan Kwai Fong 蘭桂坊

Select **Lan Kwai Fong** or start the native game with `--place lkf`. The arrival looks uphill on D’Aguilar Street towards California Tower on the left and Butterfly on the right. Take the turn beside the street plate to look back towards the video walls.

## Visual references

- [California Tower and the café in May 2022](https://commons.wikimedia.org/wiki/File%3AHK_%E4%B8%AD%E7%92%B0_Central_%E8%98%AD%E6%A1%82%E5%9D%8A_Lan_Kwai_Fong_%E5%BE%B7%E5%B7%B1%E7%AB%8B%E8%A1%97_D%27Aguilar_Street_May_2022_SS2_38.jpg) informed the setback, canopy, shallow steps, wraparound lights, stone cladding, open counter and corner sign. The [evening view from 2015](https://commons.wikimedia.org/wiki/File%3AHK_Central_LKF_night_Carlifornia_Tower_base_32_D%27Aguilar_Street_Lan_Kwai_Fong_Jun_2015_PM.JPG) shows the tall glazed lobby.
- The [display installation at 23 D’Aguilar Street](https://da-age.io/s1/lan-kwai-fong) shows the paired screens, square light boxes and two-storey window on the corner. The [street view with a taxi](https://cdn.concreteplayground.com/content/uploads/2024/01/Hong-Kong-2.jpg) shows how the bar terraces, posts, crowd and kerbs fit around it.
- [Hong Kong Film Promotion’s street views](https://fpf.ccidahk.gov.hk/tc/location/detail.php?id=111) and [the uphill billboard](https://billboardhk.com/view.php?sid=13) informed the projecting signs and the graphic above the bend.

These photos served as visual references. The game draws its own geometry, billboard graphics and light patterns. The scene combines observations from several years. The campaigns, signs, bar interiors and pedestrian groups are an interpretation. The sharply changing elevations farther down the side lanes follow the existing terrain grid.

## In the game

The scene is attached to the near tile at `(-6, 26)`. The origin is at the junction, near game coordinates `(-936.3, 4199.4)`. The local axes follow the two surveyed streets. The game’s existing traffic timetable supplies the moving cars, and the pavement lookup places the shoppers. The ordinary city crowd limit applies.

The material named `LED` accepts a tint and intensity. It uses the game clock for repeatable animation, including on the Fast renderer. The horizontal texture ranges 0–1, 2–3, 4–5 and 6–7 select a moving ribbon, a soft wash, a grid of illuminated cells and hanging gold lights. Split panels can share a continuous range. Surface lettering and the hotel motif are separate geometry.

For a reproducible view of a taxi coming down the street, use the following command from the project root.

```sh
build/harbour --at -931.94086 31.48068 4198.39377 -2.13 .205 --drone \
  --seed 852 --time 159.93 --weather 2 --quality 3 --fov 64.5 \
  --no-hud --size 1920 1080 --samples 4 --capture shots/lkf.png
```

The native `tests/lkf.cpp` check exercises the four quality levels, validates fixture triangles and lights, checks clearances under the signs and replays the crowd out of sequence. It also walks from the starting place to the junction, checks the signs are in view, and verifies that the café tables stop a player walking towards them.
