"""Check shared launch conditions without a window or a running server."""
from pathlib import Path
import subprocess
import sys

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root/'tools'))
from walks import NATIVE, SCENES, GALLERY, native_scenes

game = Path(sys.argv[1]).resolve()
assert NATIVE.read_text(encoding='utf-8') == native_scenes(), 'Regenerate with tools/walks.py --write-native'
guide = (root/'docs/walks.md').read_text(encoding='utf-8')
output = subprocess.check_output([game, '--scenes'], encoding='utf-8')
ids = [line.split('\t',1)[0] for line in output.splitlines()]
assert ids == [row[0] for row in SCENES]
assert ids[:3] == ['harbour', 'nathan', 'uphill'] and len(ids) == len(set(ids)) == 33
for name in ids:
    assert guide.count('| `'+name+'` |') == 1, name
    for suffix in ('.webp','-thumb.webp'):
        assert (GALLERY/(name+suffix)).read_bytes()[8:12] == b'WEBP', name
    # Consume both earlier options and later overrides outside the shortcut.
    subprocess.run([game, '--mute', '--scene', name, '--quality', '3', '--film80', '--help'],
                   stdout=subprocess.DEVNULL, check=True)
for command in (['--scene'], ['--scene', 'not-a-start', '--help']):
    result = subprocess.run([game, *command], capture_output=True)
    assert result.returncode and b'--scene' in result.stderr, result.stderr
print(f'{len(ids)} native scene starts match the guide and launch options')
