# Temple Street 廟街

Choose **Temple Street** in Places or launch with `--place temple-street`. The arrival faces the south gate from Jordan Road. Walk north under 16 rows of lanterns, past 26 food stalls, then cross Nanking Street to reach 20 souvenir stalls under striped awnings. Both blocks stream with the existing Kowloon streets.

## Scene and sources

* The [mapped gateway footprint](https://www.openstreetmap.org/way/880775624) sets the centre and rotation of the columns. The pedestrian route follows the [food street](https://www.openstreetmap.org/way/1454667927) and the [next block](https://www.openstreetmap.org/way/102640445). The arch and road axes differ slightly.
* The [Hong Kong Museum of History archive](https://hk.history.museum/documents/Activities/ES-Unit/%E6%A0%A1%E9%9A%9B%E9%A6%99%E6%B8%AF%E6%AD%B7%E5%8F%B2%E6%96%87%E5%8C%96%E5%B0%88%E9%A1%8C%E7%A0%94%E7%BF%92%E6%AF%94%E8%B3%BD%E5%BE%97%E7%8D%8E%E4%BD%9C%E5%93%81/2nd/2_J_2.pdf#page=5) gives the approximate 10.5 m height and 8.9 m width. The lettering follows [Bauhinia's transcription](https://bau.com.hk/web/article/1305390315821842432/web/content_1305390315821842432.html), the [Hong Kong Tourism Board entrance photograph](https://www.discoverhongkong.com/eng/place-to-go/travel.guide-temple-street-night-market.html) and the [view back towards Jordan Road](https://commons.wikimedia.org/wiki/File:HK_Yau_Ma_Tei_%E5%BB%9F%E8%A1%99_%E5%A4%9C%E5%B8%82_Temple_Street_night_market_01_gate_Apr-2013.JPG).
* [The Standard's night market photograph](https://www.thestandard.com.hk/news/article/58820/Food-stalls-to-light-up-night-market) informed the alternating lantern sizes and the colour change along the street. [Cathay's hawker photographs](https://www.cathaypacific.com/cx/en_HK/inspiration/hong-kong/brief-poignant-history-hong-kongs-street-food-hawkers.html) show the red pendants, gabled food carts and illuminated side menus.
* The [pawn shop association](https://www.pawn.com.hk/?mod=site_pawn_assoc_member) places Ming Sang at 221 Temple Street. Its green bat-and-coin sign follows the [view above the lanterns](https://says.com/my/lifestyle/places-to-visit-hong-kong-night-life). [Time Out's market photograph](https://www.timeout.com/hong-kong/shopping/temple-street-night-market) and [the souvenir lane](https://www.nowgoseeit.com/blog/temple-street-night-market) informed the next block.

The game depicts a festival evening. Lanterns and market fittings stay in place across weather settings. Stall layout, menus, prices and crowds are illustrative. The references guided the geometry and colour palette. All storefront and menu imagery comes from the game's existing texture sheets. Customers, walkers and vendors use the game's animated character rigs and crowd budget. The main aisles and both outer pavements stay open. On High and Ultra, approach the stalls to see printed shirts, miniature street signs and harbour postcards.

## Check the scene

```sh
cmake --build build --target harbour_temple_street
ctest --test-dir build -R '^temple_street$' --output-on-failure
build/harbour --place temple-street --quality 3 --seed 852 --time 5.208333 --fov 53
build/harbour --at 533.87276 6.265 1484.0416 .254 .148 --drone --weather 2 --quality 3 --time 8 --fov 46
```

The test checks mesh indices, normals, degenerate geometry, pedestrian paths and solid stall footprints at all four quality settings. The promo tracks in [tools/promo.py](../tools/promo.py) keep the simulation clock continuous over the cut. At 24 fps the gate approach runs for 67 frames from 5.208333 seconds, followed by 34 frames down the aisle from 8 seconds.
