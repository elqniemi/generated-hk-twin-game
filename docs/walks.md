# Hong Kong on foot, on deck and through glass

Open **Harbour-Walks.html** next to **Harbour.html** in the extracted browser edition. On the temporary playtest site, choose **Walks**. Use the arrow keys to browse a district or select **Film** for the twelve playable stops from [One Frame Ahead](one_frame.md). Pick a lens and press **Play this scene**. Start the game, then use your browser’s Back button to return to the guide. The guide uses pictures from the native renderer. In a desktop browser, Ctrl-click or Cmd-click to keep the guide open in a separate tab. Traffic, the clock and the light can change as you play.

The names in the first column below work as hashes on the guide, for example `Harbour-Walks.html#uphill`. They also work with the native `--scene` option. Add overrides after the name. The in-game **P** list is separate.

Open `Harbour-Walks.html#film` to start the film route. A link such as `Harbour-Walks.html#film/nathan` opens the upper deck with warm 35 mm selected. If you choose a different lens, returning with Back or reloading the same tab keeps that choice. Sharing the link still suggests 35 mm to the next visitor.

| Edition | Start above the harbour | Start on the upper deck | Start below the signs |
|---|---|---|---|
| Linux archive | `./Play --scene harbour` | `./Play --scene nathan --film80` | `./Play --scene uphill` |
| Windows PowerShell | `.\Harbour.exe --scene harbour` | `.\Harbour.exe --scene nathan --film80` | `.\Harbour.exe --scene uphill` |
| Source build | `./play --scene harbour` | `./play --scene nathan --film80` | `./play --scene uphill` |

For the sharpest desktop preset with a 30 fps target, choose **Ultra** and **Auto 30**. The browser also accepts `?quality=3&scale=auto` and native builds accept `--quality 3 --auto-scale`. **High** keeps the wet glass and local lighting at a lower cost. Use **F3** to see how the current machine handles that scene. **H** hides the HUD.

## Three places to start

| Scene | Route |
|---|---|
| `harbour` | From above the Tsim Sha Tsui waterfront at blue hour, pan across the wheel and the illuminated roofs. Use the wheel on the mouse to narrow the view, **Space** and **Ctrl** to change height. |
| `nathan` | Look out of the upper deck of the number 2 to the Star Ferry. The start is 450 seconds into the trip. Press **2** on High or Ultra to bring the drops into focus. Press again to look at the signs. On touch use **More → Focus rain**. The preview shows the near setting. You start focused on the street. |
| `uphill` | Hold **W** on the right pavement of D’Aguilar Street. Pass the cool lamp, cross Wo On Lane on the stripes and follow the rail to the Lan Kwai Fong signs. Look back downhill. The straight walk takes about 29 seconds at walking pace. |

## Streets and shops

Move with **WASD** and look with the mouse. **1** switches between the original jog and a walk. **B** cycles Eyes, Camcorder, Body cam and 35 mm. Adjust sway, softness and motion blur in **Esc**. **V** advances the weather. **L** finds named buildings, shops and landmarks.

| Scene | Route |
|---|---|
| `street` | This is the ordinary Mong Kok start. Follow the brick pavement past the red bus stop. Walk beneath the projecting signs and look into the side streets. |
| `seven` | Walk straight into 7-Eleven. Pass the checkout, follow the aisle to the chillers and come back through the door. **Esc → Doors → Use** gives you manual control with **E** on either side. |
| `grocery` | Enter PARKnSHOP. Follow the shelves to the back wall and try the other aisle on the return. |
| `shop` | Approach Yiu Fung Store from the pavement. **R** returns you to the street from a shop. [Shop access](retail.md) explains how door and aisle clearances are chosen. |
| `lane` | The Mong Kok back lane starts beside a grate. Walk straight along the channel. The tiled wall returns, service cabinets, notices and pipes sit close to the route. |
| `lamp` | Lower the camera from the amber light in Sham Shui Po. Look along the gutter and follow the light towards the next pool on the pavement. |
| `led` | Compare the blue light in Kowloon. Follow the passage between the shop buildings and look up at the windows beyond the lamp. |
| `minibus` | Start on the 27M near Mong Kok Station. Follow the façade past the near window as the vehicle pulls away. |
| `tram` | From the upper deck of a tram on Des Voeux Road, turn to look along the covered shops. **T** changes travel speed. |
| `island` | Ride the 5B at night. **E** requests a stop. **C** changes the view. |
| `driver` | Start at a stop in the number 2 cab. Use **W** to move away and **S** to brake. Watch the clear arcs follow the wipers. See [transit](surface_transit.md) for doors and stops. |

## Hills and moving steps

| Scene | Route |
|---|---|
| `flight` | Step between the handrails of 19E. Release **W** as the steps separate. Stay on until the exit plate, then walk to the next landing. |
| `market` | Ride the moving walkway above the Central Market approach. Walk across each landing on the way towards Wellington Street. |
| `descent` | Board at the top near Conduit Road. **Esc → Mid-Levels → Auto** restores Hong Kong service hours. The [service guide](hillside.md) describes the opposing machines and direction changes. |
| `steps` | Keep walking straight up through the trees. Look down at the grooves and worn lips as you climb individual risers. |
| `trail` | Follow Sir Cecil’s Ride around the hill. Compare the grade along the path with the slope just outside its tread. |
| `peak` | Start at Victoria Peak in clear daylight. Zoom down the harbour or use **F** to fly over it. |

## Waterfront and island crossings

Use **Y → 5** from the street. Select **STAR**, **CC** or **PC** with the arrows and reverse direction with **R**. **E** visits the pier. Follow the gates and press **T** to wait for the vessel, then **E** to board. **Enter** in the planner starts on deck. Walk in from the gangway and press **X** near an empty seat. **C** cycles the deck, rail and external view. **T** accelerates long crossings and the simulation slows near the berth. On touch, **Rail**, **Wake** and **Deck** cycle through the views. **Speed up** and **1× speed** switch the pace of the crossing. The joystick returns when you stand up on deck. Times are simulated. See the [vessels](ferry_vessels.md) and [geography](ferry_geography.md).

| Scene | Route |
|---|---|
| `arcade` | From the view of Central Pier 7’s clock, follow the pavement left to the end of the rail. Cross towards the arches and turn left for the ticket gates. The counter fronts are scenery. |
| `gate` | Walk through the entrance beneath the canopy at Central Pier 7. Follow the yellow strip to the Star Ferry berth. |
| `kowloon` | Start facing the Tsim Sha Tsui gates. Follow the rails to the gangway for Central. |
| `star` | Start inside the Star Ferry. Walk past the wooden seats. Follow the aisle aft to the central stairs and climb towards the bow. |
| `departure` | Look back from the upper rail 81 seconds into the trip. Follow Pier 7, the wheel and the lit office towers as the gap widens. Press **C** for the wake and **C** again to walk. |
| `sailing` | See the night crossing from outside at the angle of the third photograph in the film. Move the mouse to orbit the boat. |
| `wake` | Follow the wakes through the rain. Press **C** to return to the deck. |
| `cheung` | Board the fast ferry from Central Pier 5. Walk the cabin and use **T** on the open section. |
| `cheung-pier` | Walk inland from the Cheung Chau pier, then return to the berth for Central. |
| `peng` | Board at Central Pier 6 and look back at the island skyline from the upper rail. |
| `peng-pier` | Follow the decking into Peng Chau and turn back for the ferry to Central. |
| `ozone` | Enter [Ozone](ozone.md) on ICC level 118 at blue hour. Use **E** at the bar, **X** near a free seat and **R** to return to street level. The lift also works in both directions. |
| `terrace` | Look past the window posts towards the wheel and the lights on the island. Turn around and walk back into the lounge. |

## Record the walk

The gameplay walk lasts 51.5 seconds at 1920 × 1080 and 30 frames per second. It follows Mong Kok, 7-Eleven, the hillside steps, escalator 19E and the Central gates. After a wide harbour view, it follows the Star Ferry deck and wake, the Ozone counter and the terrace. The on-foot sections use Body cam. The wide views use Eyes. The sound comes from the game.

Run from the repository root with a built native client and FFmpeg. Use `xvfb-run -a` before the Python commands that launch the game on headless Linux. New gallery captures also need ImageMagick with WebP support. A capture produces a 1440 × 810 view and a 288 × 162 menu image from the same uncompressed frame. The guide loads the route list and small pictures first, then upgrades the selected view as larger pictures arrive. Everything stays in one offline HTML file.

```sh
python3 tools/walks.py --check-native
python3 tools/walks.py --capture build/harbour
python3 tools/harbour_walk.py --binary build/harbour --proof raw/harbour-walk/proof
python3 tools/harbour_walk.py --binary build/harbour --clips raw/harbour-walk/clips dist/Harbour-Walk.mp4
```

To rebuild just the offline guide from the checked-in pictures, run `python3 tools/walks.py`. After changing the route list, run `python3 tools/walks.py --write-native`, rebuild the native game and capture the changed entries with `--only`. The two-minute [short film](one_frame.md) has its own shot list and soundtrack.
