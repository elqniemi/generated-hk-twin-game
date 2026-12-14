# Harbour 香港 · a 30-second gameplay film

A Star Ferry crosses Victoria Harbour. The cut follows the rail line, pulls back from a dribble at [Choi Hung Estate](choi_hung.md) and follows the car from Macchina into the harbour tunnel. At dusk a taxi leads into [Times Square](times_square.md). Two shots carry the camera through [Temple Street](temple_street.md), then a turn in [Lan Kwai Fong](lkf.md) reveals the corner screens. The last shot flies backwards from the Observation Wheel.

The game renders all twelve shots at Ultra with seed 852. Both edits run for exactly 720 frames at 24 fps. The four location names appear in traditional Chinese and English. The music, gameplay sound and lens effects follow the same cut times in both editions.

## Local deliverables

| File in `captures/` | Picture | Intended use |
| --- | --- | --- |
| `Harbour-LinkedIn-4x5.mp4` | 1080 × 1350 | Mobile feed |
| `Harbour-LinkedIn-16x9.mp4` | 1920 × 1080 | Landscape feed and desktop |
| `Harbour-LinkedIn-4K.mp4` | 3840 × 2160 | Full-resolution landscape upload |
| `Harbour-Hong-Kong-4K.mp4` | 3840 × 2160 | UHD master |
| `Harbour-cover-4x5.jpg` and `Harbour-cover-16x9.jpg` | Feed dimensions | Upload thumbnails |
| `Harbour-cover-4x5.png` and `Harbour-cover-16x9.png` | Native frames | Matching covers |

The feed camera uses a 1728 × 2160 render with a separate lens for each move. That keeps the train pass, court, clock and uphill signs visible. The landscape renders use 3840 × 2160 throughout. The 1080p and portrait editions downsample from those renders. Each MP4 has a streaming index at the beginning, H.264 High Profile video in BT.709 and stereo AAC at 48 kHz. The LinkedIn files have bitrate caps below the [Sharebox upload limit](https://www.linkedin.com/help/linkedin/answer/a521719). The 4K upload uses a 24 Mbps video cap and a 5 Mbit buffer. Keep the higher-bitrate UHD master for projection or editing.

## Reproduce the cut

Build the [native game](../README.md#start-on-linux) first. Use a graphical session or Xvfb with OpenGL 3.3, Python 3.11 or newer, NumPy, SciPy, Pillow, OpenCV, FFmpeg with libx264 and AAC, and ffprobe. The titles use Lato Bold and Black and Noto Sans CJK HK Bold in the system font folders specified in [promo_titles.py](../tools/promo_titles.py). Allow 90 GB free for both raw passes, audio and exports. The game itself has no dependency on the editing tools.

Run these commands from the project root, using the Python environment with the editing dependencies installed. Omit `xvfb-run -a` with a local display.

```sh
python tests/promo.py
xvfb-run -a python tools/promo.py --binary build/harbour
xvfb-run -a python tools/promo.py --binary build/harbour --feed
python tools/promo_sound.py
python tools/promo_finish.py
python tools/promo_finish.py --feed
python tools/promo_finish.py --upload-4k
python tests/promo.py captures/Harbour-LinkedIn-*.mp4 captures/Harbour-Hong-Kong-4K.mp4
```

[The recorder](../tools/promo.py) also accepts individual shot names, for example `--proof square central` to check two moves at low resolution. It skips takes with matching input tracks and complete buffers. Use `--redo` after changing the game, shaders or data. Append `--feed` for the portrait camera. [The finishing script](../tools/promo_finish.py) accepts `--proof` to inspect graded frames or `--draft` to encode a small review copy from completed takes.

The encoder saves each finished shot to `raw/promo/encoded/`. After an interruption, repeat the same finishing command to resume. After changing only the mix or the MP4 metadata, add `--remux` to each finishing command above. This reuses the compressed pictures. It also works after discarding the large raw colour and depth buffers.

## Picture and sound

* The native recorder advances the existing simulation five times per frame. Alongside the RGBA render it writes 2,000 stereo sample pairs per frame. The optional `HARBOUR_FILM_DEPTH` file holds the near plane and bottom-up GL depth values as 32-bit floats at the internal render resolution. Use render scale 1 for the film.
* The compositor uses depth to pull focus and place the opening letters behind the towers. The grade combines a curve per scene, warm highlights, cool shadows, bloom, horizontal streaks and a soft lens vignette. Animated signs, reflections, trains and market crowds come from the game.
* [Crossing](../tools/promo_sound.py) is an original 16-bar instrumental at 128 BPM, written for the project's [synthesizer](score.md). One bar spans exactly 45 frames. Plucked strings, horns, percussion, stereo sweeps and the game mix share the same 48 kHz clock. The final limiter allows headroom for AAC encoding.
* [The audit](../tests/promo.py) checks the camera and steering tracks, decodes every exported picture and sound sample, verifies all eleven cuts, and checks timestamps, brightness, repeated frames, loudness and oversampled audio peaks.

The videos and intermediate buffers in `raw/promo/` are local outputs. The four scene notes above link to the photographs used as visual references. See the [map, model and sound credits](sources.md) for the game data.
