# One Frame Ahead

A night clerk finds three photographs at the till. The first is a covered escalator. The second is a clock at the pier. The third is a boat seen from above the harbour. Each time the clerk reaches one of those places the frame briefly matches the print.

On the last ferry there is a fourth print, still on the bench. Somebody has just photographed the clerk from behind. The camera turns back towards the empty seat.

There are no titles, subtitles or voice-over. The writing in the film belongs to Hong Kong. The locations, buses, payment terminals and shopfronts belong to the present. The warm print, slow shutter, focus changes, intermittent step printing and rough edges borrow from Hong Kong street cinema of the 1990s. This is an original animated short rendered in the game engine. The actors, interiors and city are computer-generated. Faces and some street geometry still show that origin.

## Watch and revisit

| File in `dist` | Contents |
|---|---|
| `One-Frame-Ahead.html` | Local player for both editions, the walkthrough and links to the corresponding playable scenes. Keep it beside the media files and the extracted browser edition. |
| `One-Frame-Ahead.mp4` | 120 seconds, 1,280 × 720, 24 frames per second, H.264 CRF 15 with film tuning, stereo AAC at 256 kb/s |
| `One-Frame-Ahead-Lite.mp4` | The same 2,880 frames encoded from the graded RGB originals at CRF 21 with a 10 Mb/s video ceiling, stereo AAC at 192 kb/s |
| `One-Frame-Ahead-Score.flac` | The original instrumental score, separate from the location mix |
| `Harbour-Walk.mp4` | A separate [51.5-second gameplay walk](walks.md#record-the-walk) at 1080p30 |

Open **Film** in **Harbour-Walks.html** to play twelve locations in story order. It suggests warm 35 mm throughout. Choose a different lens at any time. The guide opens the ordinary simulation, so it leaves you in control of the camera. On High or Ultra, press **2** on a wet passenger ride to change focus. In a native build try `--scene nathan --quality 3 --film80`. To start focused on the rain, add `--window-focus glass`.

| Elapsed | Camera and sound |
|---|---|
| 0–14 s | A 27M minibus window, the Mong Kok pavement and a convenience store. The first pulse comes from the street. The sound of the scanner cuts through the humming chillers. |
| 14–23 s | The angle drops to the counter and then closes on the clerk's eyes. The three prints give the next minute its shape. |
| 23–40 s | Out on the kerb, into traffic, then upstairs on route 2. For seven seconds the weight of the shot moves from the signs on Nathan Road to the rivulets on the window and back. |
| 40–56 s | A train hand strap, the shop canopies from a tram and the first match as the camera steps onto escalator 19E. |
| 56–72 s | The view from a 5B bus gives way to the Central Pier 7 clock. The minute hand moves to 11:29. The deadline comes from the [Star Ferry timetable](https://www.starferry.com.hk/en/service). |
| 72–91 s | Gates, a wide view across the water, the third match and a walk down the passenger aisle. Listen for the change in room sound under the roof. |
| 91–115 s | The clerk at the rail, towers sliding through the window, the fourth print and the reverse to the empty bench. |
| 115–120 s | The camera falls behind the ferry. The last synthesizer chord hangs over the wake. |

## How it was made

- [The edit](../tools/one_frame.py) drives the native simulation. The camera follows input tracks in the same streets and vehicles as the game. The offline build raises the Ultra skyline limit to 16.8 km, with a far plane at 18 km and detailed landmarks up to 960 m. Haze, buildings and terrain still control actual visibility.
- [The prop](../src/keepsake.hpp) carries stills from the actual escalator, clock, ferry and rail shots on small pieces of paper in the scene. The [fictional clerk](../art/film/README.md) has articulated hands, a moving head and eyes, and a generated portrait used for complexion detail. The till display and red scanner light move across the curved lenses of his glasses. These film assets stay outside the playable download.
- [The exposure and focus pass](../tools/one_frame_lab.py) reads rendered colour, depth and the changing camera basis. [Passenger glass](../tools/film_window.py) projects droplets and trails onto the vehicle's different panes and tests them against foreground depth. The lab applies depth-dependent iris blur, colour curves, highlight diffusion, grain and small variations in exposure. The longer shutter and skipped exposures are confined to selected movements.
- [The score and mix](../tools/night_score.py) synthesize the instruments at 48 kHz. A slow pulse, delayed keys and changing pad voicings move in and out of the street, rain and engine recordings made by the simulation. The score is original. Public announcements and dialogue are omitted.

The [Hong Kong Film Promotion and Facilitation Section's location library](https://fpf.ccidahk.gov.hk/en/location/detail.php?id=147) and [night views of the pier](https://commons.wikimedia.org/wiki/File%3ACentral_Star_Ferry_Pier_Night.jpg) informed the lighting and geometry of the arcade. Photographs of [Sai Yeung Choi Street](https://lydsblg.blogspot.com/2015/10/sai-yeung-choi-street-mong-kok.html), the [escalator canopy](https://www.heinbockel.eu/2023/10/22/the-central-mid-levels-escalator-hong-kongs-hidden-champion-of-public-transport/) and [convenience stores](https://streetfoodguy.com/hong-kong-711/) informed the projecting signs, fittings and interior light. No downloaded reference frame is inserted into the edit.

## Reproduce the render

Use the repository root, the normal Linux build dependencies, Python with NumPy, SciPy and OpenCV, and FFmpeg with libx264, AAC and FLAC. The verification step also uses ffprobe. Allow at least 35 GiB of working space for the raw takes, graded frames and encodes. On headless Linux prefix the three commands that run the native renderer with `xvfb-run -a`.

```sh
cmake -S . -B build-real-film -G Ninja -DCMAKE_BUILD_TYPE=Release -DHARBOUR_FILM_MASTER=ON
cmake --build build-real-film --target harbour --parallel 3
export OPENBLAS_NUM_THREADS=1
python3 tools/one_frame.py list
python3 tools/one_frame.py plates
python3 tools/one_frame.py proof nathan notice ferry wake
python3 tools/one_frame.py shoot
python3 tools/one_frame.py finish --workers 4
python3 tools/one_frame.py compact
python3 tests/edition_media.py
# With the gameplay walk and the scene guide in dist
python3 tools/screening.py
# Optional collection after producing the comparison and browser edition
python3 tools/package-collection.py
```

The shot folders in `raw/one-frame` hold raw colour, depth, camera rays where needed, stereo sound, controls and a take manifest. The default `shoot` reuses complete takes with matching input tracks and arguments. After changing the renderer, an asset or the printed pictures, explicitly request the relevant takes again, for example `python3 tools/one_frame.py shoot notice --force`. Then run `finish` and `compact` again. Refresh the paper inserts as well if a photograph changed. The grade cache keys include the recorded take metadata and the lab code. Different graphics drivers can produce slightly different pixels.
