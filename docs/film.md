# Harbour 香港, five minutes of gameplay

The native game supplies all 7,200 frames and the live soundscape. The cut is 1920 × 1080 at exactly 24 frames per second with seed 852. It mixes normal play, the camcorder, interface views and directed drone flights. The editor cuts between locations and times of day. The Mong Kok to Yau Ma Tei ride stays in one shot, including boarding and leaving the carriage. The train and Observation Wheel sequences use the game's faster ride controls.

| Start | Chapter | What to look for |
| --- | --- | --- |
| 0:00 | Victoria Harbour | Ferry traffic, opening montage and the skyline |
| 0:24 | Mong Kok | Street movement, rain, shopfronts and the tape camera |
| 1:04 | Below Nathan Road | Entrance, underground walk, route map and the 32-second ride at 1:30 |
| 2:02 | Above Yuen Long | Long Ping viaduct and Airport Express carriage |
| 2:18 | Inside the city | Mikiki, Dragon Centre, offices and a furnished flat |
| 2:46 | Macchina | Enter from Gloucester Road, look around the car and sit facing the bar |
| 3:09 | Gloucester Road | McLaren cockpit and chase cameras, then the Western Harbour Crossing at night |
| 3:27 | Island trails | Victoria Park, Braemar Hill, the Peak and Lugard Road |
| 3:58 | After dark | Station cuts, rain, the Clock Tower, Yuen Long and the Observation Wheel |
| 4:44 | The crossing | Harbour flight and closing credits |

The default 48 kHz stereo track has an [original instrumental score](score.md). Select **Game audio only** in a player with track selection to hear the world by itself. A separate optional track contains 38 location captions in English and traditional Chinese. Both audio tracks are mastered for the film. The game ambience track includes gain changes and short fades at edits.

## Recreate the film

Build the release game first. Use a graphical session or Xvfb, Python 3 with NumPy and SciPy, FFmpeg and ffprobe with libx264, AAC, ALAC and libass support, plus Lato and Noto Sans CJK HK for title graphics. Allow at least 18 GB free for the intermediate captures, audio and final file. The runtime has no dependency on these editing tools.

```sh
python tools/score.py
xvfb-run -a python tools/showcase.py --proof --samples 9
xvfb-run -a python tools/showcase.py --jobs 2
python tools/master.py --audit
python tools/master.py
python tools/master.py --check
python tests/film.py
```

Omit `xvfb-run -a` with a local display. The proof renders only selected points along each track. The full command simulates five 120 Hz steps and synthesizes 2,000 stereo sample pairs for each delivered frame. The 46 scenes use High or Ultra at render scale 1, lossless H.264 4:4:4 intermediate video and ALAC audio under `raw/showcase/clips/`. The master uses a single final H.264 CRF 15 encode in BT.709 4:2:0 and two AAC stereo tracks. The deliverable is `shots/Harbour-Hong-Kong-1080p24.mp4`.

The [edit](../tools/showcase.py) defines individual movements, looks, key events, flight paths and cut lengths. The [mastering script](../tools/master.py) checks tracks and timing, mixes audio, renders text and writes chapters. To replace a shot after a scene or control change, use for example `xvfb-run -a python tools/showcase.py --redo threshold`, then rerun the mastering commands. Without `--redo` existing clips are reused. The included checks compare input tracks, frame counts and formats. They do not detect a change of game assets. A clean render from the same commit is preferable to reusing older clips. The original film was captured in batches as individual scenes were completed. Later scenery changes, drivers and encoders can change the pixels.

The map opens at 1:26 with the 98-station network in view. A recording-only `Z` event asks the city map to fit the planned trip. The camera interpolates the zoom in logarithmic space, tracking the destination through the move. The recording event `A` closes the city map and returns to the platform. This sequence uses the live map and route planner. Selected street, café and drone shots use [camera motion blur](rendering.md#shutter-and-gpu-features) with individual shutter angles in `Scene.options`.

The final decode test uses Python 3.11 or newer. It reads all 7,200 frames and both soundtracks, checks presentation times, lighting variation, holds, silence, peaks, chapters and captions. The map pauses play from 1:26 until the player closes it. Only the optional game-only mix is silent there.

The movie, proofs, intermediate files and audio renders are local build outputs. Only the scripts and game assets are in version control. See [source credits](sources.md) and [camera controls](rendering.md).
