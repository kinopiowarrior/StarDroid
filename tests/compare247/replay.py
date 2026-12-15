"""Check one replay using the desktop peer, app simulation and any paired recording."""
from pathlib import Path
import argparse, hashlib, json, os, subprocess, tempfile
from measure import measure
from capture import compare

root = Path(__file__).resolve().parents[2]
ref = json.loads((root / 'validation/parity247.json').read_bytes())
arg = argparse.ArgumentParser(description=__doc__)
for key in ('core', 'out', 'jdk', 'annotations', 'peer', 'replay'):
    arg.add_argument(key, type=Path)
args = arg.parse_args()
core, out, jdk, annotations, peer, replay = (path.resolve() for path in
    (args.core, args.out, args.jdk, args.annotations, args.peer, args.replay))
sha = hashlib.sha256(replay.read_bytes()).hexdigest()
row = next((v for v in ref['replays'] if v['sha256'] == sha), None)
if not row:
    raise SystemExit('Replay is outside the 247 manifest')
env = {k: v for k, v in os.environ.items() if k not in
       ('SD_TERRAIN_TABLES', 'SD_SAMPLE_TIMES', 'SD_DUMP_TERRAIN', 'SD_UNIT_TIMELINE')}
with tempfile.TemporaryDirectory(dir=out) as work:
    d = Path(work)
    java = dict(env, SD_EXTRA_TRACE=str(d/'desktop.deep'))
    if row['peerTerrainDelta']:
        java['SD_TERRAIN_TABLES'] = str(out/'desktop/delta')
    cp = os.pathsep.join(map(str, (out/'desktop', peer/'classes', annotations)))
    with (d/'desktop.cross').open('wb') as f:
        subprocess.run([jdk/'bin/java', '-Xmx380m', '-XX:ActiveProcessorCount=1', '-cp', cp,
                        'ReplayCross', core, replay, str(row['duration'])],
                       env=java, cwd=root, stdout=f, check=True)
    frames = len((d/'desktop.cross').read_bytes().splitlines()) - 1
    if not 0 < frames <= row['duration']:
        raise RuntimeError('Unexpected desktop frame count')
    native = dict(env, SD_EXTRA_TRACE=str(d/'app.deep'))
    if 'captureName' in row:
        schedule = out/'samples'/(row['captureName']+'.tsv')
        raw = schedule.read_bytes()
        if hashlib.sha256(raw).hexdigest() != row['sampleSchedule']:
            raise RuntimeError('PC sample schedule has changed')
        (d/'times').write_bytes(b''.join(x.split()[0]+b'\n' for x in raw.splitlines()))
        native['SD_SAMPLE_TIMES'] = str(d/'times')
    subprocess.run([out/'match', core, replay, d/'app', str(frames)],
                   cwd=root, env=native, check=True)
    result = measure(d/'desktop', d/'app', frames)
    if 'captureName' in row:
        result['capture'] = compare(d/'app.raw', schedule)
        for group in ('groups', 'setup'):
            result['capture'][group] = {str(k): v for k, v in result['capture'][group].items()}
    keys = ['frames', 'initial', 'counts', 'first', 'split', 'traces']
    if 'capture' in row:
        keys.append('capture')
    changed = [key for key in keys if row.get(key) != result.get(key)]
    report = out/(row['id']+'.json')
    report.write_text(json.dumps(result, indent=2)+'\n')
    print(row['id'], 'of', row['duration'], 'compared', frames, 'different', result['split'],
          'first by group', result['first'], 'saved to', report)
    if changed:
        raise SystemExit('Changed from the 247 measurement: '+', '.join(changed))
