# Victoria Harbour signs and architectural lighting

Look across the water from Tsim Sha Tsui at blue hour. The wide view shows the bands of light along Gloucester Road. On the Star Ferry from Central, the red Prudential sign marks the Kowloon end of the crossing. From Ozone, use the southern terrace for the Hong Kong Island elevations.

The game uses a composite period. Advertisers change over time, including between editions of the tourism site. These simplified marks, campaign layouts, dimensions, mounting hardware, light levels and timing are artistic reconstructions. The game has no ad server, live feed or tracking. It implies no endorsement by the businesses shown.

## Placement references

| Site | Sign in the game | Basis |
|---|---|---|
| AIA Central | AIA | [Tourism Commission building entry](https://www.tourism.gov.hk/symphony/english/participating/participating_hk_14.html) |
| 38 Gloucester Road | YF Life 萬通保險 | [YF Life's rooftop installation](https://www.yflife.com/en/about-us/newsroom/brand-new-yf-life-led-rooftop-sign-inaugurated/) |
| Immigration Tower | FWD | [Tourism Commission screen entry](https://www.tourism.gov.hk/symphony/english/participating/participating_hk_06.html). The heading and older page title name different advertisers. |
| Harcourt House | Samsung | [Historical advertiser](https://www.tourism.gov.hk/symphony/textonly/english/participating/participating_hk_09.html) and [sign designer's portfolio](https://www.poadesign.hk/en/pride.php) |
| Star House | Prudential | [Kowloon screen entry](https://www.tourism.gov.hk/symphony/english/participating/participating_kl_07.html) |
| Sheraton Hong Kong | China Construction Bank 中國建設銀行 | [Kowloon screen entry](https://www.tourism.gov.hk/symphony/english/participating/participating_kl_09.html) |
| CITIC Tower | CITIC | [Harbourfront proposal, May 2011](https://www.hfc.org.hk/filemanager/files/TFHK_20110525_ppt_item4.pdf#page=11). Adapted to the upper facade. |
| Talon Tower | LEAD Capital | [38 Connaught Road West](https://www.tourism.gov.hk/symphony/english/participating/participating_hk_27.html) |
| The Sun's Group Centre | S.A.S. 時捷電氣 | [English listing](https://www.tourism.gov.hk/symphony/english/participating/participating_hk_02.html) and [Chinese listing](https://www.tourism.gov.hk/symphony/textonly/tc_chi/participating/participating_hk_02.html) |

Seven other signs interpret the names of surveyed buildings. These are HSBC, China Resources, Sun Hung Kai Properties, COSCO, Wing On, ICBC and Standard Chartered. The host building IDs come from the [mapped world](sources.md). These seven are inferred art placements. See also [the history of Hong Kong rooftop billboards](https://zolimacitymag.com/hong-kongs-skyline-icons-rooftop-billboards/).

## How it works

Thirteen signs hold a fixed mark. FWD, Samsung and CCB crossfade to a second composition on separate 26, 27 and 29 second cycles. Time compression on a ferry leaves the display clock at ordinary speed. The boards remain in the live drawing pass, including when Fast caches the skyline. All sixteen share a 1024 × 1024 two-channel coverage texture on the landmark texture unit. The first channel controls lettering and the other controls an independently coloured emblem. The shader combines these with the campaign and filters the LED pattern below a pixel. A fully visible distant set costs two submissions, 32 front triangles and 16 instanced backs. Within 524 m it gains braces, rails and uprights.

Rebuild the masks with Python 3, Pillow, Lato, Liberation Serif and Noto Sans CJK installed at the paths in [the generator](../tools/harbour_signs.py).

```sh
python3 tools/harbour_signs.py
cmake --build build --target harbour_skyline_media
./build/harbour_skyline_media
```

The test projects each post or wall bracket into both resolutions of its host. It checks sight direction, the atlas cells, the distance at which a host retires, and the distant mesh budget. These native camera positions make individual placements easy to inspect.

```sh
./build/harbour --at 623 91 3011 -3.09 .038 --drone --weather 0 --fov 47
./build/harbour --at 463 51 3005 0 .036 --drone --weather 5 --fov 51
./build/harbour --at 499 96 4171 3.112 .053 --drone --weather 2 --fov 36 --time 2
```

## Architectural lighting

Watch the Hong Kong Convention and Exhibition Centre from a Star Ferry heading to Tsim Sha Tsui. The New Wing has an amber atrium under a dark curved roof, cooler reception bays and lights along the edge of the quay. At close range, the suspended lights shift behind the glass frames as the camera moves. The building shape comes from the survey. The lighting is an interpretation of [the waterfront roof](https://www.tourism.gov.hk/symphony/english/participating/participating_hk_05.html) and [a night view of the atrium](https://www.gmpmarmiegraniti.it/it/progetti/hong-kong-convention-and-exhibition-centre.asp).

On the Kowloon side, look for the lantern above the [former railway clock tower](https://www.amo.gov.hk/en/historic-buildings/monuments/kowloon/monuments_43/index.html). Its four distant backlights align with the working clock seen on foot. Farther east, warm light catches the alternating facets of the Hong Kong Museum of Art. This adapts the [renovated cladding and glass galleries](https://design-anthology.com/story/hk-museum-art) to the older outline in the survey.

The [light patterns](../data/shaders/city_lights.glsl) use the same metre coordinates in both material programs. They reuse the daytime texture and average subpixel features over the footprint of a pixel. These are exterior lighting effects. No interior room meshes, light maps or point lights are loaded. The [fittings](../src/skyline_civic.hpp) add 112 triangles at the convention centre, 40 at the museum and 16 at the clock tower. Each visible site adds one static batch after dusk. The [skyline check](../tests/skyline.cpp) verifies the attachment of each strip and marker to both resolutions of its host.

Run these from the project root for the surface checks, the glass facade, the ferry view, the museum and the view from the Ozone terrace.

```sh
cmake --build build --target harbour_skyline
./build/harbour_skyline
./build/harbour --at 825 35 3620 3.05 .076 --drone --weather 0 --fov 47
./build/harbour --surface ferry-star-1 --surface-ride --surface-time 229 --car-view 1 --yaw 1.04 --pitch .034 --weather 0 --fov 38
./build/harbour --at 766 14 2912 .061 .044 --drone --weather 0 --fov 47
./build/harbour --at -445.62 490 1765.28 2.595 -.17 --weather 0 --fov 45
```
