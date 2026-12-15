"""Bundle the offline browser edition, player, media and comparison viewer.

Run tools/package-browser.py and tools/screening.py first. The game archive
and its manifest are independent, so nobody has to download the video to play.
"""
from argparse import ArgumentParser
from hashlib import sha256
from pathlib import Path
import shutil
import tempfile
from zipfile import ZipFile, ZipInfo, ZIP_STORED, ZIP_DEFLATED

DIST = Path(__file__).resolve().parents[1]/'dist'
OUT = DIST/'Harbour-Collection.zip'
MEDIA = ('One-Frame-Ahead.html', 'One-Frame-Ahead.mp4', 'One-Frame-Ahead-Lite.mp4',
         'One-Frame-Ahead-Score.flac', 'Harbour-Walk.mp4', 'Star-Ferry-Comparison.html')
START = """Harbour 香港

Extract everything into one folder before opening any file.

Watch
Open One-Frame-Ahead.html in a browser with H.264 playback. Select Film
or Walkthrough, then press Play. Use the chapters to revisit a location.
Explore this scene opens the game guide in a new tab. The Film route
suggests warm 35 mm at every stop. You can also play either MP4 directly.

Play
Open Harbour-Walks.html for the photographic guide. It starts above
Victoria Harbour at blue hour. The next stops are the number 2 bus on
Nathan Road and the uphill walk to Lan Kwai Fong. Open Harbour.html
to start in Mong Kok in the rain. See PLAY.txt for the controls.

Compare
Open Star-Ferry-Comparison.html for six views of the trip out of Central.
Move the divider or change the two presets. Ride this view opens the game
at the same location with automatic resolution enabled.

The score is an instrumental FLAC. The videos use the city and ferry mix.
The game runs locally with WebGL 2. Times and routes are simulated.
""".encode()


def digest(stream):
    h = sha256()
    for chunk in iter(lambda: stream.read(1024*1024), b''):
        h.update(chunk)
    return h.hexdigest()


def entry(name):
    item = ZipInfo(name)
    item.create_system = 3
    item.external_attr = 0o100644 << 16
    item.compress_type = ZIP_DEFLATED if name.endswith('.html') else ZIP_STORED
    return item


def manifest():
    rows = [sha256(START).hexdigest()+'  START-HERE.txt\n']
    for name in MEDIA:
        with (DIST/name).open('rb') as f:
            rows.append(digest(f)+'  '+name+'\n')
    return ''.join(rows).encode()


def verify(path):
    with ZipFile(path) as archive, ZipFile(DIST/'Harbour-WebGL.zip') as game:
        extras = [*MEDIA, 'START-HERE.txt', 'MEDIA-SHA256SUMS']
        if sorted(archive.namelist()) != sorted(game.namelist()+extras):
            raise ValueError('Missing or duplicated collection entry')
        if archive.read('SHA256SUMS') != game.read('SHA256SUMS') or archive.read('MEDIA-SHA256SUMS') != manifest():
            raise ValueError('Outdated game or media')
        for listing in ('SHA256SUMS', 'MEDIA-SHA256SUMS'):
            for line in archive.read(listing).decode().splitlines():
                expected, name = line.split('  ', 1)
                with archive.open(name) as f:
                    if digest(f) != expected:
                        raise ValueError('Mismatched file '+name)
        print(len(archive.namelist()),'verified files,',path.stat().st_size,'bytes')


def package():
    with tempfile.TemporaryDirectory(dir=DIST) as tmp:
        path = Path(tmp)/OUT.name
        # The offline engine is already compressed and contains the location
        # guide. Keep the existing compressed entries exactly as shipped.
        shutil.copyfile(DIST/'Harbour-WebGL.zip',path)
        with ZipFile(path,'a') as archive:
            archive.writestr(entry('START-HERE.txt'),START)
            for name in MEDIA:
                with (DIST/name).open('rb') as src, archive.open(entry(name),'w') as dst:
                    shutil.copyfileobj(src,dst,1024*1024)
            archive.writestr(entry('MEDIA-SHA256SUMS'),manifest())
        verify(path)
        path.replace(OUT)


if __name__ == '__main__':
    args = ArgumentParser(description=__doc__)
    args.add_argument('--verify',action='store_true')
    if args.parse_args().verify:
        verify(OUT)
    else:
        package()
