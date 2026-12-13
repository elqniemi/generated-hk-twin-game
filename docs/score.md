# Harbour Light

An original instrumental cue for the five-minute Hong Kong gameplay cut. Run
`.venv/bin/python tools/score.py` from the repository root with NumPy and SciPy.
An optional positional argument changes the output path. The default is
`raw/score/Harbour.wav`, a stereo 48 kHz float32 WAV of 14,400,000 frames per
channel. The score is generated offline and independent of the game build.
It uses fixed seeds, analytic oscillators, filtered noise and synthetic rooms.
No recordings, sample libraries, soundfonts or network access are used.

Align frame zero with the start of the cut. At 120 BPM in 4/4, each bar is
96,000 audio frames or 48 video frames at 24 fps. The last chord lands at
298 seconds and decays inside the cut.

| Seconds | Musical cue |
| --- | --- |
| 0–24 | Opening string call, accelerating pulse, title impact at 16 |
| 24–64 | Neon streets, syncopated bass and plucked ostinato |
| 64–122 | Rail rhythm, stripped back at 92 for train sound and speech |
| 122–138 | Elevated skyline, theme on a broad half-time beat |
| 138–166 | Daytime shops and apartments, offbeat keys |
| 166–204 | Racing café, octave bass and a rising four-on-the-floor groove |
| 204–238 | Hills, long bowed melody and answering strings |
| 238–284 | Heartbeat, chase, full theme in octaves from 262 |
| 284–300 | Return to the harbour, resolution in A major |

The standalone reference render measured −17.2 LUFS integrated, −2.2 dBTP
and 9.3 LU of loudness range. The 92–122 second passage averages −28.9 LUFS
to leave room for announcements. Keep the score on one continuous track so
normalization across individual shots does not defeat that level change.

For a level check, run
`ffmpeg -hide_banner -nostats -i raw/score/Harbour.wav -af ebur128=peak=true:framelog=verbose -f null -`.
Measure the combined mix again after adding game audio and encoding.
