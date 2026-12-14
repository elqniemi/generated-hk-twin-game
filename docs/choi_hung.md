# Choi Hung Estate 彩虹邨

Press **P** and choose **Choi Hung Estate** to start on the roof of the car park. Follow the painted centre line to the basket in front of Tan Fung House. A player practises on the near court. Walk past the benches to reach the steps to the footbridge on the far side.

```sh
./play --seed 852 --quality 3 --place choi-hung
```

## From the survey to the court

The [building data](sources.md) identifies car park 1108224404 and Tan Fung House 1108224227. [The Young Reporter’s photo essay](https://tyr-jour.hkbu.edu.hk/2023/12/12/a-glimpse-inside-hong-kongs-iconic-choi-hung-estate-amidst-redevelopment-talks/) identifies the block facing the courts and shows how residents use the roof. The long edge of the garage gives the direction of the court. The court centre in the game's local HK1980 frame is at (4396.49, −1727.14) m. The finish sits 6 cm above the 11.4 m surveyed deck. Sheet `T11-NE-A` of the Lands Department aerial map informed the layout of the playing areas and their relationship to the blocks.

The [photographs of the court and housing blocks](https://www.yogawinetravel.com/an-insiders-travel-guide-to-the-most-colourful-places-in-hong-kong/) informed the colours, palm crowns, projecting stair cores and strips of windows. The [view across the basketball court](https://www.triptipedia.com/tip/gr4Ra8I/how-to-get-to-hong-kongs-colourful-basketball-courts) informed the hoop supports, four-colour surface and sight lines. The player, residents, open windows, laundry and apartment details are illustrative. The game generates the scenery and uses its own character rigs.

The [plan](../src/choi_hung_plan.hpp) leaves openings at four stairwells and two footbridges. The street network still carries pedestrians to the roof. Railings follow the roof edge so they leave the playing surface open. [The court renderer](../src/choi_hung.hpp) uses a two-link arm pose to follow the ball's 0.866-second bounce. A full-size hoop places the rim 3.05 m above the court.

## Checks

```sh
cmake --build build --target harbour_choi_hung
ctest --test-dir build -R '^choi_hung$' --output-on-failure
```

The [test](../tests/choi_hung.cpp) checks static geometry across four presets, samples a complete dribble, checks the rim support and parapet collisions, and walks between the court and a raised bridge in both directions.
