"""Publishable *static files* for Cloudflare. No account or network needed."""
from argparse import ArgumentParser
from pathlib import Path
import re
import tempfile
import zipfile

from web_assets import snapshot
from walks import render as scene_guide

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'dist' / 'hongkongtwinthegame'
LIMIT = 25 * 1024 * 1024


def launcher(data):
    html = data.decode('utf-8')
    edits = {
        '<title>Harbour 香港</title>': '''<title>hongkongtwinthegame · 香港</title>
<meta name="description" content="Walk Hong Kong, ride the MTR, drive across the harbour and explore the city from above.">
<meta name="robots" content="noindex,nofollow">''',
        'aria-label="Harbour first-person explorer"': 'aria-label="hongkongtwinthegame first-person explorer"',
        '</header>': ' <a href="Harbour-Walks.html" style="color:var(--amber)">Walks</a></header>',
        '<h1>Harbour</h1>': '<h1>hongkong<span>twin</span>thegame</h1>',
        '</style>': '''h1{font-size:clamp(15px,6.5vw,54px);letter-spacing:-.06em;white-space:nowrap;margin-left:-.04em}
h1 span{color:var(--amber)}
footer div:first-child{max-width:100%}
</style>''',
        ' · MTR · Wheels Transit</div>': (' · MTR · Wheels Transit · '
            '<a href="credits.txt" target="_blank" rel="noopener">Credits and licences</a></div>'),
        'Preparing the offline world…': 'Preparing Hong Kong…',
        'Reload Harbour': 'Reload game',
    }
    for old, new in edits.items():
        if html.count(old) != 1:
            raise ValueError(f'Update the hosted launcher for the new template near {old!r}')
        html = html.replace(old, new)
    return html.encode('utf-8')


def credits():
    # Keep notices with the build without publishing the development tree.
    sources = (ROOT / 'docs/sources.md').read_text(encoding='utf-8')
    speech = (ROOT / 'docs/sound.md').read_text(encoding='utf-8')
    voice = next(line for line in speech.splitlines() if 'canto-tts-nano' in line and 'https://' in line)
    text = sources + '\n## Station announcements\n\n' + voice + '\n'
    text = re.sub(r'\[([^\]]+)\]\(([^)]+)\)',
                  lambda m: m[1] + (' <' + m[2] + '>' if m[2].startswith('https://') else ''), text)
    text = re.sub(r'^#+ ', '', text, flags=re.MULTILINE).replace('**', '')
    for name in ('licenses/Lato.txt', 'licenses/Noto.txt', 'third_party/earcut.LICENSE'):
        text += '\n' + Path(name).name + '\n\n' + (ROOT / name).read_text(encoding='utf-8')
    for name in ('stb_image.h', 'stb_image_write.h'):
        header = (ROOT / 'third_party' / name).read_text(encoding='utf-8')
        start = header.rindex('ALTERNATIVE A - MIT License')
        text += '\n' + name + '\n\n' + header[start:header.index('ALTERNATIVE B', start)]
    return text.encode('utf-8')


def package(build):
    files = {path: item[0] for path, item in snapshot(build, static=True).items()}
    files['index.html'] = launcher(files['index.html'])
    files['Harbour-Walks.html'] = scene_guide(hosted=True)
    files['_headers'] = (ROOT / 'cloudflare/_headers').read_bytes()
    files['credits.txt'] = credits()
    files['robots.txt'] = b'User-agent: *\nDisallow: /\n'
    for name, blob in files.items():
        if not 0 < len(blob) <= LIMIT:
            raise ValueError(f'{name} has invalid asset size {len(blob)}')
    return files


def verify(folder, files):
    if folder.is_symlink() or any(p.is_symlink() for p in folder.rglob('*')):
        raise ValueError('The upload directory must not contain links')
    paths = {p.relative_to(folder).as_posix() for p in folder.rglob('*') if p.is_file()}
    if paths != set(files):
        raise ValueError(f'Unexpected or missing files: {paths ^ set(files)}')
    with zipfile.ZipFile(folder.with_suffix('.zip')) as z:
        if sorted(z.namelist()) != sorted(files):
            raise ValueError('Unexpected or missing ZIP entries')
        for name, blob in files.items():
            if (folder / name).read_bytes() != blob or z.read(name) != blob:
                raise ValueError('Asset mismatch: ' + name)


def write(files):
    OUT.parent.mkdir(exist_ok=True, parents=True)
    with tempfile.TemporaryDirectory(dir=OUT.parent) as temp:
        stage = Path(temp) / OUT.name
        archive = stage.with_suffix('.zip')
        # A ZIP with index.html at the root also works for manual static uploads.
        with zipfile.ZipFile(archive, 'w') as z:
            for name, blob in sorted(files.items()):
                path = stage / name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(blob)
                z.writestr(zipfile.ZipInfo(name), blob, zipfile.ZIP_DEFLATED, 3)
        verify(stage, files)
        # A fresh directory prevents old versions or stray files leaking into a deploy.
        if OUT.is_symlink():
            raise ValueError('Refusing to replace a symlink')
        if OUT.exists():
            OUT.rename(Path(temp) / 'previous')
        stage.rename(OUT)
        archive.replace(OUT.with_suffix('.zip'))


if __name__ == '__main__':
    parser = ArgumentParser(description=__doc__)
    parser.add_argument('build', type=Path, nargs='?', default=ROOT / 'build-web')
    parser.add_argument('--verify', action='store_true', help='Check the upload tree without changing it')
    args = parser.parse_args()
    files = package(args.build)
    if args.verify:
        verify(OUT, files)
    else:
        write(files)
    print(f'{OUT}: {len(files)} files, {sum(map(len, files.values())):,} bytes, '
          f'largest asset {max(map(len, files.values())):,} bytes')
