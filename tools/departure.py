"""Capture the same Star Ferry poses on Fast, High and Ultra into an offline viewer."""
from argparse import ArgumentParser
from base64 import b64encode
import json
from pathlib import Path
import re
import subprocess as sp
from urllib.parse import parse_qsl, urlencode

from walks import ROOT, SCENES, arguments

# Each anchor is relative to the deck. It follows the vessel when played.
STARTS = {item[0]: item[5] for item in SCENES}
ROUTE = STARTS['star']
ANGLES = [
    ('board', 'Gangway', ROUTE+'&fov=73', 'From the open gate, look along the timber deck to the lit cabins.'),
    ('pier', 'Pier 7', ROUTE+'&surface-time=41&view=1&yaw=2.677&pitch=-.059&fov=57',
     'Watch the trusses, columns and promenade separate as the boat gets under way.'),
    ('leaving', 'Departure', ROUTE+'&surface-time=58&view=2&yaw=2.531&pitch=-.203&fov=43',
     'Trace the bow rail and the first line of broken water along the green hull.'),
    ('sea', 'Upper rail', STARTS['departure'],
     'Look back at the wheel, the clock arcade and their reflections from the upper rail.'),
    ('wake', 'Wake', ROUTE+'&surface-time=82&view=2&yaw=-.563&pitch=-.329&fov=46',
     'Look along the propeller wash towards the stern and the distant towers.'),
    ('rain', 'Night rain', ROUTE.replace('weather=0','weather=5')+'&surface-time=98&view=2&yaw=2.255&pitch=-.177&fov=48',
     'Compare the cabin lights and the highlights breaking up in the rain.'),
]
PRESETS = {0:'Fast', 2:'High', 3:'Ultra'}


def capture(binary, root):
    root.mkdir(exist_ok=True, parents=True)
    for name, _, query, _ in ANGLES:
        for quality in PRESETS:
            output = root/f'{name}-{quality}'
            print(output.name, flush=True)
            cmd = [binary.resolve(), '--size','1280','720', '--samples','3', '--mute','--no-hud',
                   '--quality',str(quality), *arguments(query), '--capture',output.with_suffix('.png')]
            with output.with_suffix('.log').open('w') as log:
                sp.run(cmd, check=True, stdout=log, stderr=sp.STDOUT, cwd=ROOT)


def read(folder, compact):
    # The standalone viewer uses the actual lossless captures. Compress
    # only the inline preview for sending through a limited-size viewer.
    result = []
    for name, title, query, note in ANGLES:
        if compact and name not in ('leaving','sea','wake'):
            continue
        row = dict(name=name, title=title, query=query, note=note, presets=[])
        pose = None
        for quality, label in PRESETS.items():
            base = folder/f'{name}-{quality}'
            log = base.with_suffix('.log').read_text()
            dims = re.search(r'Scene (\d+) x (\d+) (RGBA\w+)', log)
            work = re.search(r'(\d+) triangles, (\d+) draws, GL 0,',log)
            player = re.search('^Player .*',log,re.M)
            if not (dims and work and player) or pose and pose != player[0]:
                raise ValueError(f'Unmatched, failed or incomplete capture {base}')
            pose = player[0]
            image = base.with_suffix('.png')
            if compact:
                data = sp.check_output(['magick',image,'-resize','880x495','-quality','88','webp:-'])
                mime = 'webp'
            else:
                data = image.read_bytes()
                if not data.startswith(b'\x89PNG\r\n\x1a\n') or data[16:24] != b'\0\0\x05\0\0\0\x02\xd0':
                    raise ValueError(f'Expected an original 1280 by 720 capture in {image}')
                mime = 'png'
            params = dict(parse_qsl(query, keep_blank_values=True))
            params.update(quality=quality, scale='auto')
            row['presets'].append(dict(label=label, url='Harbour.html?'+urlencode(params),
                pixels=dims[1]+' × '+dims[2], buffer=dims[3], triangles=int(work[1]), draws=int(work[2]),
                src='data:image/'+mime+';base64,'+b64encode(data).decode('ascii')))
        result.append(row)
    return result


def render(folder, compact=False):
    data = read(folder, compact)
    doc = (ROOT/'web/departure.html').read_text(encoding='utf-8')
    doc = doc.replace('@mode@', 'inline' if compact else 'standalone')
    payload = json.dumps(data,ensure_ascii=False,separators=(',',':')).replace('<',r'\u003c')
    return doc.replace('@captures@',payload)


if __name__ == '__main__':
    parser = ArgumentParser(description=__doc__)
    parser.add_argument('--capture',type=Path,metavar='NATIVE_BINARY')
    parser.add_argument('--folder',type=Path,default=ROOT/'raw/star-comparison')
    parser.add_argument('--compact',action='store_true',help='Use three angles and a smaller WebP preview')
    parser.add_argument('output',type=Path,nargs='?',default=ROOT/'dist/Star-Ferry-Comparison.html')
    args = parser.parse_args()
    folder = args.folder.resolve()
    if args.capture:
        capture(args.capture, folder)
    args.output.parent.mkdir(exist_ok=True, parents=True)
    args.output.write_text(render(folder,args.compact), encoding='utf-8')
    print(args.output, args.output.stat().st_size, 'bytes')
