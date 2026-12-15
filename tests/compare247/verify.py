"""Recompute the published totals from the individual measurements. Optional APK check."""
from pathlib import Path
import hashlib, json, sys
if not __debug__:
    raise SystemExit("Run without -O")
base = Path(__file__).resolve().parents[2]/'validation'
def read(prefix):
    return json.loads((base/(prefix+'247.json')).read_bytes())
doc = read('parity')
rows = doc['replays']
full = [v for v in rows if v['frames'] == v['duration']]
partial = [v for v in rows if v['frames'] != v['duration']]
assert len({v['sha256'] for v in rows}) == len(rows) == 119
assert [(v['id'], v['frames'], v['duration'], v['desktopEnd']) for v in partial] == [
    ('r1d6ce7cbc', 14988, 34408, 'RESTART')]
assert partial[0]['split'] == 0
assert len(full) == 118
assert all(not v['initial'] for v in rows)
for v in rows:
    assert len(v['first']) == len(v['counts']) == len(doc['fields'])
    for start, count in zip(v['first'], v['counts']):
        assert (count == 0 and start is None) or (0 < count <= v['split'] and 0 < start <= v['frames'])
    assert (v['split'] == 0) == all(a == b for a, b in v['traces'].values())
marker = doc['marker']
assert [(v['id'], v['split'], v['first']) for v in full if v['split']] == [
    (marker['replay'], 1, [6004, None, None, None, 6004, None, None, None, None])]
assert (marker['frame'], marker['resumed']) == (6004, 6005)
caps = [v['capture'] for v in rows if 'capture' in v]
assert len(caps) == 66
for c in caps:
    assert c['matched'] == c['samples'] and c['first'] is None
    assert set(c['groups']) == set(c['setup']) == {'1','3','5','7'}
    assert all(g['split'] == 0 and g['tested'] == c['samples'] for g in c['groups'].values())
assert doc['totals'] == dict(files=len(rows), full=len(full), allMatched=sum(not v['split'] for v in full),
    frames=sum(v['frames'] for v in full), splits=sum(v['split'] for v in full),
    partial=sum(v['frames'] for v in partial), samples=sum(v['samples'] for v in caps),
    matchingSamples=sum(v['matched'] for v in caps),
    sampleFields=sum(g['tested'] for v in caps for g in v['groups'].values()),
    setupDifferences=sum(not all(v['setup'].values()) for v in caps))
for pool, count, frames in [('paired', 20, 214413), ('extra', 5, 163748)]:
    early = [v['earlyTest'] for v in rows if v['pool'] == pool and 'earlyTest' in v]
    assert len(early) == count and sum(v['frames'] for v in early) == frames
seq = read('sequences')
assert len(seq['cases']) == seq['sequences'] == 491
assert sum(v['frames'] for v in seq['cases']) == seq['frames'] == 141574
assert all(v['native'] == v['pc'] and v['sync'] == v['different'] == 0 for v in seq['cases'])
assert sum(v.get('beforeRecall', {}).get('different', 0) for v in seq['cases']) == 1344
terrain = read('regions')
assert terrain['pc'] == seq['exeSha256']
assert len(terrain['layouts']) == terrain['unique'] == 24
assert sum(v['cells'] for v in terrain['layouts']) == terrain['tiles'] == 378880
for v in terrain['layouts']:
    assert v['differentTiles'] == v['differentSplits'] == v['differentComponents'] == 0
    assert v['links']['missingLinks'] == v['links']['extraLinks'] == 0
for k, field, n in [('queries','testCount',60653),('before','priorDifferences',7482),('after','differences',0)]:
    assert sum(v['links'][field] for v in terrain['layouts']) == terrain[k] == n
edge = read('edges')
assert [v['received'] for v in edge['burrowing']] == [0, 1]
assert len(edge['drone']) == 9 and all(v['remaining256'] == (v['hp']-v['damage'])*256 for v in edge['drone'])
apk = read('android-default')
assert apk['versionCode'] == doc['build'] == 247
assert apk['alignment16KiB'] and apk['v2'] and apk['v3']
assert apk['libraries'] == read('android-native')['libraries']
assert apk['nativeReceiptSha256'] == hashlib.sha256((base/'android-native247.json').read_bytes()).hexdigest()
if len(sys.argv) > 1:
    data = Path(sys.argv[1]).read_bytes()
    assert len(data) == apk['apkBytes'] and hashlib.sha256(data).hexdigest() == apk['apkSha256']
print('Verified', doc['totals'])
print('PC sequence frames', seq['frames'], 'region checks', terrain['queries'])
