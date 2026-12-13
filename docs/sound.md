# Harbour sound

## Integration

In `src/main.cpp`, `Harbour::render` publishes the scene **immediately before `display();`**, outside the draw conditional. This replaces the four scalar assignments and uses the current camera, vehicles, map and weather. Pausing also silences the native mixer during menus, including when a train is about to leave.

```cpp
if (sound.active) {
    if (ui.panel == PLAY)
        sound.update(*this, presets[r.weather], nature::habitat(), mobility::detail::fleet);
    sound.paused = ui.panel != PLAY;
}
```

`Harbour::start` sets the mute state before the SDL callback can run.

```cpp
if (!options.batch()) {
    sound.enabled = !options.mute;
    sound.paused = true; // wait for the first gameplay snapshot
    sound.open();
}
```

In `src/exploration.hpp`, `Explore::tick` stores `float wasAirborne=player.jump;` alongside the previous stride phase before advancing the player. At the end of the tick it sends one event for a landing or step.

```cpp
if (!player.flying && player.jump == 0 && player.slide <= 0) {
    if (wasAirborne > 0) sound.step = 1.55f;
    else if (int(phase / PI) != int(player.phase / PI)) sound.step = 1.f;
}
```

Keep `sound.tone=1` for lifts. `Explore::interact` calls `ride(tr);` alone for boarding. The mixer follows door motion and timing directly, so `Explore::tick` needs no door chime trigger. The optional fourth argument to `sound.update` is the fleet function itself. Omitting it leaves out individual boat engines and wakes. The browser preload includes `data/sound.hk`. CTest registers `sound` and `sound_world`.

The native `--film` path uses the same scene update. `Recording::open` sets the mute state and seed, loads the pack and marks the sound active while leaving SDL closed. After each frame, `Recording::write` calls `sound.generate(block.data(), hk_sound::hz / 30)` for exactly 1,600 stereo pairs. Only one consumer may generate from a given `Sound` instance.

The original six atomic scalar controls and `Sound::generate(float*,int)` still work. The frame count is in stereo pairs of 48 kHz float32 samples. After the first scene publication the mixer uses snapshots for continuous parameters. `step` accepts a positive weight and `tone` requests a two-note chime. Multiple instances of the same event within one generated block coalesce.

## How the scene drives the mix

Call `open()` on the game thread after `db.init()`. It validates the speech pack before the first SDL callback. During play one producer publishes a value snapshot through a three-slot mailbox. One consumer owns the DSP state. The browser calls the same generator on its main thread. The generator reads resident samples and lock-free atomics, with no locks, file access or heap allocations. Streamed tile and train pointers stay on the game thread. The listener caches the pedestrian heads in nearby survey tiles because the renderer releases the original vectors after upload.

| Source | Simulation inputs and audible results |
| --- | --- |
| Walking | The surface grid distinguishes asphalt, concrete, clay or interlocking pavers, and granite. Trail classification, a bridge deck, a metal escalator, indoor use and the coach floor supply additional cues. Eight material profiles change the heel impact, toe slap, grit, floor resonance and wet splash. Gait events alternate feet. |
| Outdoors | Weather, terrain height, trees, shore samples and daylight change gusts, leaf noise, rain impacts, water, birds and insects. Bird calls keep their bearing through head turns. The optional marine layer uses the same voyage positions, speeds and seed offsets as the rendered boats. |
| Streets | The closest active vehicle uses its seeded traffic loop, bus class, distance, bearing and radial speed. Wet tyres, a quieter layer of other lanes, occasional horns, nearby pedestrians and shopfronts fill the street. Surveyed pedestrian heads use the 54-second visual cycle in both fragment shaders. Fallback poles use a slow locator only. |
| Stations | HVAC hum and airflow, overlapping Cantonese fragments, a diffuse four-delay room response, nearby escalator rollers and fare-gate chimes. The closest active train uses the projected position along its consist, including when its middle has passed the listener. |
| Riding | Wheel rotations, paired axle impacts, motor harmonics, regeneration, brake squeak, signed track curvature, open viaducts, tunnel pressure and passing trains. Acceleration comes from the scheduled speed on either side of the current time. The listener's seat and facing direction change the balance between the two bogies and the five door pairs. Servos, air release, lock impacts and closing tones follow the door animation and platform side. |

The default world seed is 852. Independent random streams vary impacts, ambience and conversations without advancing the simulation RNG. Identical control values and event times reproduce identical samples in one build across different audio block sizes. A seed change clears the delay lines and restarts the generators. Native scheduling and browser queuing can move the sample at which a live input arrives. The existing browser queue can retain about 0.2 seconds of already scheduled audio when pausing or muting.

## Bilingual announcements

The train's current service and `stops[train.next].station` select the spoken name. A chime leads into “下一站，油麻地。Next station, Yau Ma Tei.” on a southbound Tsuen Wan Line departure from Mong Kok. The 98 Cantonese station readings are keyed by code. There are 37 additional English readings for translations and particular English pronunciations. Other romanized place names use their local reading in both languages. A departure is announced once above 2.65 m/s when enough time remains, including at the fourfold ride speed.

“車門即將關閉。The doors are closing.” plays near a departing train or inside it. The 4.19-second cue starts at about 8.4 seconds remaining. Arriving late skips speech if it would overlap the closing beeps. A held terminus stays quiet. Changing trains or leaving the relevant scene cancels stale speech. The voice briefly lowers the ambient mix. These original phrases are for the simulation. No official announcement, alert recording, voice clone or reference speaker was used.

The optional `data/sound.hk` contains 16 kHz mono samples with eight-bit logarithmic companding. The mixer interpolates them at 48 kHz. The HPA2 header contains a little-endian FNV-1a checksum over the payload. Length-prefixed prompts precede the station-code/name pairs in the exact order of `data/stations.txt`, then twelve incidental Cantonese lines. The loader checks bounds, checksum and all codes. If the file is absent, damaged or out of order, synthesis, chimes and door sounds still work. Only speech and the sampled crowd fragments are lost.

The loudspeaker, rooms, trains, crowds and birds are approximations. The design uses one synthetic voice, pitch and excerpt variation for the crowd, a dominant vehicle and a dominant train. It does not model acoustic propagation through every wall. Speech was checked with local recognition, waveform edits and route tests. The recognizer identified the door warning and 油麻地 in an actual game recording. Several station readings still merit review by a fluent Cantonese listener, especially 柯士甸 (Austin) and 奧運 (Olympic), for which it returned different words.

## Optional speech rebuild

Normal native and offline web builds use the supplied pack. The offline baker uses [typangaa's canto-tts-nano](https://huggingface.co/typangaa/canto-tts-nano/tree/fe17418a293d9be85685ddf750b0cfef9c88abb4), the [canto-tts SDK](https://github.com/typangaa/canto-tts) and the [OpenMOSS MOSS-TTS-Nano model and audio codec](https://github.com/OpenMOSS/MOSS-TTS), all published under [Apache 2.0](https://www.apache.org/licenses/LICENSE-2.0). The [model card](https://huggingface.co/typangaa/canto-tts-nano#default-voice) describes the default voice as generated by the model itself. The publisher keeps the training corpus private. Only original, processed output is included here. The game ships no model weights, training audio or SDK.

To reproduce the bake, first obtain the linked public snapshot at the indicated revision, including both ONNX directories. The optional first two commands below provision a development machine with the Hugging Face CLI and `uv` available. A prepared machine can run the final command disconnected. The tested host used Linux x86-64, Python 3.12.3, NumPy 2.5.5, SciPy 1.18.1 and ONNX Runtime 1.32.0 in the project's virtual environment. The direct Jyutping input avoids a text-to-phoneme dictionary dependency.

```sh
hf download typangaa/canto-tts-nano --revision fe17418a293d9be85685ddf750b0cfef9c88abb4 \
  --local-dir raw/sound-regen/model
uv pip install --python .venv/bin/python --target raw/sound-regen/py --no-deps \
  canto-tts==0.1.4 sentencepiece==0.2.3
PYTHONPATH=raw/sound-regen/py OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1 \
  .venv/bin/python tools/sound_pa.py --model raw/sound-regen/model \
  --work raw/sound-regen/takes --pack data/sound.hk
```

Use a fresh work directory after changing any text. The tool reuses existing takes, seeds each new take from its name, trims the selected spans, applies a 120–6100 Hz bandpass and lightly compresses each phrase. The release selections are in `edits()` and `EDITS`. A number such as `5.145` means take 5 starting at 145 centiseconds. An optional third component sets the end. With cached WAVs, omit `--model` to repack using only NumPy and SciPy. A complete repeat with the pinned setup produced the same 2,270,910 bytes, SHA-256 `79fed5b4510bcc712fd4d0273a428ecacafbe91c2cc19496acbd4b723244b28f`. Floating-point neural inference may vary across machines.

## Data and checks

Station codes, names and order come from the game's [MTR Corporation Limited station table](https://opendata.mtr.com.hk/data/mtr_lines_and_stations.csv), published through [DATA.GOV.HK](https://data.gov.hk/en-data/dataset/mtr-data-routes-fares-barrier-free-facilities). The listener also uses [Highways Department pavement](https://data.gov.hk/en-data/dataset/hk-hyd-csdi-pavement-polygon) and [Transport Department traffic drawings](https://data.gov.hk/en-data/dataset/hk-td-tis_16-traffic-aids-drawings-v2). The Government of the Hong Kong Special Administrative Region and the respective providers retain intellectual property rights in their data under the [DATA.GOV.HK terms](https://data.gov.hk/en/terms-and-conditions). The Transport Department's [description of audible signals](https://www.td.gov.hk/en/transport_in_hong_kong/pedestrians/pedestrian_crossing_facilities/electronic_audible_traffic_signal/index.html) informed the synthetic crossing patterns. Their in-game timings are illustrative. See [the project data credits](sources.md) for © OpenStreetMap contributors (ODbL 1.0), Lands Department and other existing map sources.

Development-only speech checks used [alvanlii's Cantonese Whisper model](https://huggingface.co/alvanlii/whisper-small-cantonese) (Apache 2.0), [SYSTRAN's faster-whisper](https://github.com/SYSTRAN/faster-whisper), [English base model](https://huggingface.co/Systran/faster-whisper-base.en) and [multilingual tokenizer](https://huggingface.co/Systran/faster-whisper-small) (MIT). No recognizer is needed to play, rebuild the pack or run the tests.

With a native CMake build in `build`, run `SDL_AUDIODRIVER=dummy ctest --test-dir build -R '^sound(_world)?$' --output-on-failure`. To compile separately and hear the examples, run the following from the repository root. Supplying a directory ending in a slash writes stereo 48 kHz, 16-bit WAVs. Omit the argument for checks alone.

```sh
mkdir -p raw/sound-check
for test in sound sound_world
do
  g++ -std=c++17 -O3 -Isrc -Ithird_party -pthread "tests/$test.cpp" src/images.cpp \
    -lglfw -lGLEW -lGL -lSDL2 -o "raw/sound-check/$test"
  SDL_AUDIODRIVER=dummy "raw/sound-check/$test" raw/sound-check/
done
```

`sound` measures peak, RMS, stereo difference, discontinuities and DC offset, compares deterministic replays, counts callback allocations, stresses the mailbox and exercises SDL mute. `sound_world` loads the real map and timetable. It checks materials, crossing phases, boats, station fixtures, platform geometry, acceleration, braking, passing trains, all destinations and held termini. Try `walk.wav` for a rainy Mong Kok walk, `ride.wav` for the platform-to-arrival sequence, and `hillside.wav` for a quieter outdoor mix.
