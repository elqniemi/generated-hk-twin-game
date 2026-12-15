"""Pack the offline HTML with source credits for Mac, Windows and Linux."""
from argparse import ArgumentParser
from hashlib import sha256
from pathlib import Path
import tempfile
import zipfile
from walks import render as scene_guide

ROOT=Path(__file__).resolve().parents[1]
OUT=ROOT/'dist'/'Harbour-WebGL.zip'
HELP="""Harbour 香港   ·   Offline browser edition

Extract the ZIP. Open Harbour.html in a desktop browser with WebGL 2 and
graphics acceleration, for example Google Chrome on macOS. This file carries
the compiled game and its whole world. No server, extensions or sign-in are
needed. The game has been tested in Chromium and Firefox on Linux. Browser
and graphics drivers on individual Macs and PCs can vary.

Open Harbour-Walks.html for the photographic guide. Keep both HTML files
in the same folder. Select Film for the playable locations in One Frame
Ahead. Choose a lens and press Play this scene, then start the game.

Auto selects a preset from the active GPU and targets 30 fps. Use High
or Ultra for rain on vehicle windows and the most street detail. If graphics stop,
Harbour retries once with a smaller canvas and adaptive resolution. Click
the scene to resume mouse control and sound. To start in compatibility
mode directly, add ?safe=1 after Harbour.html in the address bar. If
graphics stop again, open Graphics details and choose Copy details.

On Windows you can move while detailed materials load. If the driver
stalls, reload the tab or add ?shaders=quick after Harbour.html. This
keeps simpler materials for the session. Windows browsers without
parallel shader linking use those materials by default.

Select Fast on a slower device. Start in Mong Kok or choose a starting
place. Move with WASD, look with the mouse, press 1 to switch between
jogging and walking, sprint with Shift, super sprint
with Q, jump with Space and slide with C. Press E at buildings and open
train doors. P opens Places, M the city map, K the rail map, I floor plans
and L the building finder. Try Central J3 or SYP A2 in the city map. Choose
Directions or Set waypoint, and J to cancel. Z changes minimap range. O
changes orientation. Use F for the drone and B for the tape, body and 35 mm
cameras. H hides the HUD. As a passenger on a rainy bus or tram, press 2
to shift focus between street and glass. E opens manual shop doors. Try Y
then 5 for ferries and L to find Ozone or the Mid-Levels escalators.
Esc opens settings for walking sway, automatic doors, lenses, escalator
service and adaptive resolution. If the browser releases your mouse,
click inside the game to capture it again. See docs/walks.md for routes.

Start with seed 852. Try Macchina in Wan Chai or take the Tsuen Wan Line
from Mong Kok. Approach the McLaren inside Macchina. E starts driving,
U calls or parks the car, C cycles cameras and M then Drives offers six
harbour routes. The included docs describe surveyed and generated features.
Map data © OpenStreetMap contributors and the Government of the Hong Kong
Special Administrative Region. See docs/sources.md for credits.
"""

def contents():
    html=ROOT/'dist/Harbour.html'
    sources={html.name:html.read_bytes(), 'Harbour-Walks.html':scene_guide(), 'PLAY.txt':HELP.encode('utf-8')}
    assert b'pack-data' in sources[html.name] and b'pack-wasm' in sources[html.name]
    for pattern in ('docs/*.md','licenses/*.txt','LICENSE*'):
        for p in ROOT.glob(pattern):
            if p.is_file():sources[p.relative_to(ROOT).as_posix()]=p.read_bytes()
    sources['SHA256SUMS']=''.join(f'{sha256(blob).hexdigest()}  {name}\n'
        for name,blob in sorted(sources.items())).encode('utf-8')
    return sources

def verify(path,files):
    with zipfile.ZipFile(path) as z:
        if sorted(z.namelist())!=sorted(files):raise ValueError('Archive file list mismatch')
        for name,blob in files.items():
            if z.read(name)!=blob:raise ValueError(f'Browser file mismatch: {name}')
    print(f'{len(files)} verified files, {path.stat().st_size} bytes')

if __name__=='__main__':
    args=ArgumentParser(description=__doc__)
    args.add_argument('--verify',action='store_true')
    files=contents()
    if args.parse_args().verify:verify(OUT,files)
    else:
        with tempfile.TemporaryDirectory(dir=OUT.parent) as tmp:
            path=Path(tmp)/OUT.name
            with zipfile.ZipFile(path,'w') as archive:
                for name,blob in sorted(files.items()):
                    entry=zipfile.ZipInfo(name)
                    entry.create_system=3
                    entry.external_attr=0o100644<<16
                    archive.writestr(entry,blob,compress_type=zipfile.ZIP_DEFLATED,compresslevel=4)
            verify(path,files)
            path.replace(OUT)
