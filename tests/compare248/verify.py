"""Check the packaged APK and measurement inventories without any game data."""
from pathlib import Path
from collections import Counter
import sys,hashlib,json,zipfile
root=Path(__file__).resolve().parents[2]
def load(name):
    return json.loads((root/'validation'/(name+'248.json')).read_bytes())
def sha(blob):return hashlib.sha256(blob).hexdigest()
apk=Path(sys.argv[1])
meta=load('android-default')
assert meta['versionCode']==248 and meta['version']=='1.9.67'
assert sha(apk.read_bytes())==meta['apkSha256']
assert meta['v2'] and meta['v3'] and meta['alignment16KiB']
assert meta['certificateSha256']==json.loads((root/'validation/android-default247.json').read_bytes())['certificateSha256']
with zipfile.ZipFile(apk)as z:
    assert z.testzip() is None
    libs=[s for s in z.namelist()if s.endswith('.so')]
    assert len(libs)==6
    for name in libs:assert z.read(name)==(root/'native-libs'/name[4:]).read_bytes()
pc=load('frames')['cases']
assert len({(q['game'],q['case'])for q in pc})==len(pc)==6868
assert sum(q['frames']for q in pc)==1085524
assert all(q['native']==q['pc']for q in pc)
assert sum(q['referenceUpdated'] for q in pc)==32
images=load('layers')['cases']
assert len(images)==1362 and sum(q['frames']for q in images)==277282
assert len({(q.get('game','weave'),q['case']) for q in pc+images})==7728
assert Counter(q['class']for q in images)==dict(burrow=90,mine=70,fade=55,empty=38,detached=204,equal=905)
for r in images:
    assert r['sync']==0
    assert all(k!='present' and (104<=int(k,16)<114 or 124<=int(k,16)<130) for k in r['first'])
    sub=r['layers']
    assert (sub['native']==sub['pc'])==(sub['different']==0)
games=load('parity')['replays']
assert len(games)==len(set(q['sha']for q in games))==422
assert sum(q['frames']for q in games)==12921557
assert sum(q['frames']==q['total']for q in games)==412
assert sum(q['before']for q in games if q['batch']==303)==165936
assert sum(q['split']for q in games)==1
assert sum(q['total']-q['frames']for q in games)==126227
for r in games:
    if r['hashes']!=r['ref']:assert r['id']=='r3f5d3ad4a' and r['split']==1 and r['first'][0]==6004
    else:assert r['split']==0
    if r['frames']<r['total']:
        c=r['continued']
        assert c['start']==r['frames'] and c['frames']==r['total'] and not c['split']
        assert all(pair[0]==pair[1] for pair in c['traces'].values())
print('Verified APK, six libraries, both PC test inventories and all 422 replay records')
