"""Check the packaged APK and measurement inventories without any game data."""
from pathlib import Path
from collections import Counter
import sys,hashlib,json,zipfile
root=Path(__file__).resolve().parents[2]
def load(name):
    return json.loads((root/'validation'/(name+'249.json')).read_bytes())
def sha(blob):return hashlib.sha256(blob).hexdigest()
apk=Path(sys.argv[1])
meta=load('android-default')
assert meta['versionCode']==249 and meta['version']=='1.9.68'
assert sha(apk.read_bytes())==meta['apkSha256']
assert meta['v2'] and meta['v3'] and meta['alignment16KiB']
assert meta['certificateSha256']==json.loads((root/'validation/android-default248.json').read_bytes())['certificateSha256']
with zipfile.ZipFile(apk)as z:
    assert z.testzip() is None
    libs=[s for s in z.namelist()if s.endswith('.so')]
    assert len(libs)==6
    for name in libs:assert z.read(name)==(root/'native-libs'/name[4:]).read_bytes()
def field(r,lo,hi):
    return any(hex(i) in r['first'] for i in range(lo,hi))
doc=load('layers')
assert doc['exe']==json.loads((root/'validation/frames248.json').read_bytes())['exe']
rows=doc['cases']
assert len({q['case'] for q in rows})==len(rows)==10197
assert sum(q['frames']for q in rows)==1860645
assert len(doc['terrain'])==49 and all(q[-1]==0 and q[-2]>0 for q in doc['terrain'])
assert Counter(q['status']for q in rows)==dict(match=8470,detached=1622,goal=58,path=47)
old={q['case']:q for q in json.loads((root/'validation/layers248.json').read_bytes())['cases']}
again={q['case']:q for q in rows if q['suite']=='confirm'}
assert old.keys()==again.keys() and len(old)==1362
assert all(q['layers']['native']==q['layers']['pc'] and not q['sync']for q in again.values())
assert Counter(old[k]['class']for k in old if old[k]['layers']['different'])==dict(burrow=90,mine=70,fade=55,empty=38)
for q in rows:
    classes=q['status']
    layers=q['layers']
    assert (q['native']==q['pc'])==(q['different']==0)
    assert (layers['native']==layers['pc'])==(layers['different']==0)
    if classes=='match':assert not q['different'] and not layers['different']
    if classes=='detached':
        assert layers['detached'] and not layers['different'] and not q['sync']
        assert all(k!='present' and (104<=int(k,16)<114 or 124<=int(k,16)<132) for k in q['first'])
    if classes in ('goal','path'):
        base=q['baseline']
        assert q['case'].split()[4] in ('25','30')
        assert base['destination']==q['first']['0x10']
        assert all(q[key]==base[key]for key in ('native','pc','sync','different'))
        assert layers['native']==base['active'] and layers['pc']==base['pcActive']
        assert (classes=='path')==field(q,40,44)==bool(layers['different'])
issues=[q for q in rows if q.get('baseline')]
assert len(issues)==105 and sum(field(q,8,12) for q in issues)==40
assert sum(bool(q['sync'])for q in rows)==39
assert sum('0x4d' in q['first']for q in issues)==37
tracks={q['id']:q for q in load('tracks')['tracks']}
for key,expected in [('drones',[39,38,3,3,56,80,41]),('scv',[57,64,3,3,None,77,77]),
                     ('dragoon',[None,None,2,2,None,None,None]),('idle',[None]*7)]:
    frames=tracks[key]['frames']
    assert len(frames)==next(r['frames'] for r in rows if r['case']==tracks[key]['case'])
    assert [next((i for i,(x,y)in enumerate(frames,1)if x[j]!=y[j]),None) for j in range(7)]==expected
assert load('checks')['apk']==meta['apkSha256']
games=load('parity')['replays']
assert len(games)==len(set(q['sha']for q in games))==422
assert sum(q['frames']for q in games)==12921557
assert sum(q['frames']==q['total']for q in games)==412
assert sum(q['split']for q in games)==1
assert sum(q['total']-q['frames']for q in games)==126227
for r in games:
    if r['hashes']!=r['ref']:assert r['id']=='r3f5d3ad4a' and r['split']==1 and r['first'][0]==6004
    else:assert r['split']==0
    if r['frames']<r['total']:
        c=r['continued']
        assert c['start']==r['frames'] and c['frames']==r['total'] and not c['split']
        assert all(pair[0]==pair[1] for pair in c['traces'].values())
print('Verified APK, six libraries, 10,197 controlled cases, four tracks and all 422 replay records')
