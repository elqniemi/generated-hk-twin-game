"""Make the scene guide's local playback edition from the finished cuts.

Keep the player, videos, FLAC, guide and game HTML in one directory. Only
JPEGs from the actual films are embedded, so the browser can seek directly
in the original media files. Nothing here is loaded by the live game.
"""
from argparse import ArgumentParser
import base64
import json
from pathlib import Path
import subprocess

from film import encoder
from harbour_walk import SHOTS
from walks import ROOT, SCENES, FILM_STOPS


def walk_stops():
    names = {'shop':'seven', 'stairs':'steps', 'mid-levels':'flight',
             'pier':'gate', 'deck':'star', 'lounge':'ozone'}
    start = 0
    for shot in SHOTS:
        yield names.get(shot.name, shot.name), start
        start += shot.seconds


def photograph(path, second, width):
    frame = subprocess.check_output([
        encoder(), '-nostdin', '-loglevel', 'error', '-threads', '1',
        '-ss', str(second), '-i', path, '-frames:v', '1', '-an',
        '-vf', f'scale={width}:-2:flags=lanczos', '-threads', '1',
        '-q:v', '3', '-f', 'image2pipe', '-vcodec', 'mjpeg', '-'])
    if not frame.startswith(b'\xff\xd8'):
        raise ValueError(f'No picture at {second} in {path}')
    return 'data:image/jpeg;base64,' + base64.b64encode(frame).decode('ascii')


def render(directory):
    index = {s[0]:s for s in SCENES}
    movie = directory/'One-Frame-Ahead.mp4'
    walk = directory/'Harbour-Walk.mp4'
    lite = directory/'One-Frame-Ahead-Lite.mp4'
    for name in ['Harbour-Walks.html', 'One-Frame-Ahead-Score.flac', movie.name, walk.name, lite.name]:
        if not (directory/name).is_file():
            raise FileNotFoundError(directory/name)
    # Choose the instant when the rain comes into focus and give the
    # escalator and checkout enough time to come into the frame.
    offsets = {'film':{'nathan':3.7, 'flight':3.2, 'seven':2.3, 'gate':1.2},
               'walk':{'seven':5.3, 'flight':3.4, 'steps':1.25, 'gate':1.4}}
    reels = {}
    for key, title, source, times in [
            ('film', 'One Frame Ahead', movie, FILM_STOPS.items()),
            ('walk', 'Harbour Walk', walk, walk_stops())]:
        chapters = []
        for scene, start in times:
            _, _, name, zh, caption, _, _ = index[scene]
            if key == 'walk' and scene == 'wake':
                caption = 'Wake at blue hour'
            thumb = photograph(source, start+offsets[key].get(scene, 2), 288)
            chapters.append(dict(id=scene, name=name, zh=zh, caption=caption,
                                 at=start, thumb=thumb))
        reels[key] = dict(source=source.name, title=title, chapters=chapters,
                          poster=photograph(source, 2.79 if key=='film' else 2.25, 1280))
    reels['film']['lite'] = lite.name
    template = (ROOT/'web/screening.html').read_text(encoding='utf-8')
    data = json.dumps(reels, ensure_ascii=False, separators=(',',':')).replace('<',r'\u003c')
    icon = base64.b64encode((ROOT/'assets/icon.svg').read_bytes()).decode('ascii')
    template = template.replace('@style@',(ROOT/'web/guide.css').read_text(encoding='utf-8'))
    return template.replace('@icon@','data:image/svg+xml;base64,'+icon).replace('@reels@',data)


if __name__ == '__main__':
    parser = ArgumentParser(description=__doc__)
    parser.add_argument('directory',type=Path,nargs='?',default=ROOT/'dist')
    folder = parser.parse_args().directory
    out = folder/'One-Frame-Ahead.html'
    out.write_text(render(folder),encoding='utf-8')
    print(out, out.stat().st_size, 'bytes')
