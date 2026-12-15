"""Verify complete native playback and optionally the independent desktop trace."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess

here = Path(__file__).resolve().parent
root = here.parents[1]
manifest = json.loads((root / 'validation/games246.json').read_text())
extra = {r['id']:r for r in json.loads((root/'validation/depth246.json').read_text())['replays']}
p = argparse.ArgumentParser(description=__doc__)
for key in ('match', 'core', 'replays', 'out'):
    p.add_argument(key, type=Path)
p.add_argument('--id', action='append')
p.add_argument('--java', type=Path)
p.add_argument('--classpath')
a = p.parse_args()
if bool(a.java) != bool(a.classpath):
    p.error('Specify both --java and --classpath for the optional desktop simulation.')
a.out.mkdir(parents=True, exist_ok=False)
wanted = [r for r in manifest['replays'] if not a.id or r['id'] in a.id]
if not wanted:
    p.error('No replays selected')
if a.id and {r['id'] for r in wanted} != set(a.id):
    p.error('Unknown replay ID')
def digest(file):
    return hashlib.sha256(file.read_bytes()).hexdigest()
def diff(native, desktop, frames):
    left = native.read_text().splitlines()
    right = desktop.read_text().splitlines()
    assert len(left) == len(right) == frames + 1
    assert left[0] == right[0]
    first = None
    count = 0
    for frame, (u, v) in enumerate(zip(left, right, strict=True)):
        if u != v:
            count += 1
            first = first or frame
    return first, count
for r in wanted:
    name = r['id']
    source = a.replays / (name+'.rep')
    if not source.is_file():
        source = a.replays / r['repo'].split('/')[-1] / r['path']
    if digest(source) != r['sha256']:
        p.error('Wrong recording for '+name)
    logs = []
    def extended(who):
        return dict(os.environ,SD_EXTRA_TRACE=str((a.out/(name+'.'+who+'.deep')).resolve()))
    for suffix in ('-a','-b'):
        dest = a.out / (name+suffix)
        process = subprocess.run([a.match.resolve(), a.core.resolve(), source.resolve(), dest.resolve()],
                                 cwd=root, check=True, env=extended('native'), stderr=subprocess.PIPE)
        assert f'RESULT {r["frames"]} frames'.encode() in process.stderr
        logs.append(tuple(digest(dest.with_suffix(ext)) for ext in ('.bin','.txt','.cross')))
        assert digest(a.out/(name+'.native.deep'))==extra[name]['native']
    assert logs[0] == logs[1]
    assert logs[0][0] == r['trace'] and logs[0][2] == r['native']
    if a.java:
        output = a.out / (name+'.desktop')
        with output.open('wb') as f:
            subprocess.run([a.java,'-XX:ActiveProcessorCount=2','-Xmx540m','-cp',a.classpath,'ReplayCross',
                            a.core, source, str(r['frames'])],stdout=f,env=extended('java'),check=True)
        actual = diff(dest.with_suffix('.cross'), output, r['frames'])
        expected = r['desktopComparison']
        assert actual == (expected['first'], expected['split'])
        assert digest(output) == r['desktop']
        assert digest(a.out/(name+'.java.deep'))==extra[name]['desktop']
    print(name, r['map'], r['frames'], 'native trace verified',
          'and desktop comparison reproduced' if a.java else '', flush=True)
