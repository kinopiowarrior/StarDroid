"""Package the measurements without the executable, game data, or replay inputs."""
from collections import Counter
from pathlib import Path
import gzip, hashlib, json, sys
here=Path(__file__).resolve().parent
validation=here.parents[1]/'validation'
def load(path):
    return json.loads(path.read_bytes())

def state_keys(r):
    # The header tracks the original primary even after its image has gone.
    # Report that separately and always keep both complete projection digests.
    return [k for k in r['first'] if k=='present' or not
            (104<=int(k,16)<114 or 124<=int(k,16)<132)]
def state(r):
    return bool(state_keys(r) or r['sync'] or r['layers']['different'])
def stats(rows):
    counts=Counter(cases=0,frames=0,actorTicks=0,projection=0,primary=0,role=0,roleTicks=0,
        active=0,sync=0,health=0,liveImages=0,paths=0,pathTicks=0,otherPath=0,anyDifference=0)
    for r in rows:
        a=r['audit']
        path=a['pathCounts']
        counts.update(cases=1,frames=r['frames'],actorTicks=a['actors'],projection=bool(r['different']),
            primary=bool(r['different'] and not state(r)),role=bool(a['role']),roleTicks=a['role'],
            active=state(r),sync=bool(r['sync']),health=any(x in r['first'] for x in ['0x8','0x9','0xa','0xb']),
            liveImages=bool(r['layers']['different']),paths=bool(path),pathTicks=path.get('regions',0),
            otherPath=bool(set(path)-{'regions'}),
            anyDifference=bool(r['different'] or a['role'] or path or r['layers']['different']))
    return dict(counts)

def read(folder,w=4):
    records={}
    for file in sorted(folder.glob(f'*-q{w}.jsonl')):
        for line in file.open():
            row=json.loads(line)
            row['suite']=file.stem.split('-')[0]
            ident=row['case']
            if ident in records:raise ValueError(('Duplicate',folder,ident))
            row.pop('details')
            a=row['audit']
            # The two compared records and the actual in-list role are retained.
            # Scratch bytes are excluded from primary-header classification.
            for key in ('rawPrimary','livePrimary','offList'):a.pop(key)
            records[ident]=row
    return records

def put(path,obj):
    text=json.dumps(obj,ensure_ascii=False,separators=(',',':'))+'\n'
    path.write_bytes(gzip.compress(text.encode(),compresslevel=6,mtime=0)if path.suffix=='.gz'else text.encode())

def collect(work,out):
    baseline=load(validation/'layers249.json')
    reference=load(validation/'parity249.json')
    symptoms={r['case']:r for r in baseline['cases']if 'baseline' in r}
    def ordered(folder,inputs):
        found=read(work/folder)
        expected=load(work/inputs)['cases']
        assert len(found)==len(expected),(folder,len(found),len(expected))
        result=[]
        for x in expected:
            r=found[x['case']]
            assert r['suite']==x['suite']
            result.append(r)
        return result
    field=ordered('deep5','all.json')
    for old,new in zip(baseline['cases'],field[:10197],strict=True):
        assert old['case']==new['case']
        if new['case'] not in symptoms:
            for k in ['pc','native']:
                assert old[k]==new[k] and old['layers'][k]==new['layers'][k], (new['case'],k)
    controls={}
    for w in (0,1,4,16,64):
        src=read(work/'control5',w)
        assert set(src)==set(symptoms)
        for k,r in src.items():
            before=symptoms[k] if not w else controls[0][k]
            if w:
                for name in ['hostRows']:assert r['audit'][name]==before['audit'][name]
                assert r['audit']['paths'][0]==before['audit']['paths'][0]
            else:
                for f in ['pc','native']:
                    assert r[f]==before[f] and r['layers'][f]==before['layers'][f]
        controls[w]=src
    for r in field:
        if r['case'] in symptoms:assert r==controls[4][r['case']]
    tracks=load(validation/'tracks249.json')
    for row in tracks['tracks']:
        row.pop('frames',None)
        for w in (0,4):
            lines=(work/'track5'/(row['id']+f'-{w}.jsonl')).read_text().splitlines()
            row[str(w)]=list(map(json.loads,lines))
            assert len(lines)==int(row['case'].split()[2])
        assert all(a[0]==b[0]==b[1] for a,b in zip(row['0'],row['4'],strict=True))
        for name in list(row):
            if name not in ('case','id','start','0','4'):row.pop(name)
    tracks['build']=250
    blocks={'existing':field[:10197],'additional':field[10197:],
        'timers':ordered('effects5','effects.json'),'casts':ordered('spells5','spells.json'),
        'terrain':ordered('lanes5','lanes.json'),'clusters':ordered('groups5','groups.json')}
    if all((work / src).is_dir() for src in ('effects','spells','groups')):
        previous={}
        for name,folder in [('timers','effects'),('casts','spells')]:
            old=read(work/folder)
            assert set(old)==set(r['case'] for r in blocks[name])
            previous[name]=[r for r in old.values() if '0x94'in r['first']]
        incoming=[q for q in read(work/'groups').values() if 'retained'in q['audit']['pathCounts']]
    else:
        # An ordinary rerun has the current source only. Never compare the
        # release binary to itself as a substitute for the prior traces.
        prior=json.loads(gzip.decompress((validation/'observations250.json.gz').read_bytes()))
        previous=prior['priorCard']
        incoming=prior['priorStep']
    edges=ordered('edges5','test1.json')
    logical=list(read(work/'queue5').values())
    assert len(incoming)==6
    delays={str(t):{str(w):list(read(work/f'after{t}',w).values())for w in (0,4)}for t in (2,5,9)}
    reused={q['case']:q for q in field if q['audit']['role']>q['layers']['detached']}
    examples=read(work/'role5')
    assert set(reused)==set(examples)
    reuse={}
    for key,r in examples.items():
        reuse[key]=r['audit'].pop('otherRoles')
        assert r==reused[key]
    replays=[]
    for q in reference['replays']:
        current=load(work/'sc4j5'/(q['id']+'.json'))
        assert current['hashes']==q['ref'] and current['sha']==q['sha']
        replays.append(current)
    rows=[r for arr in blocks.values()for r in arr]
    measurements=dict(build=250,exe=baseline['exe'],blocks=blocks,
        controls={w:list(v.values())for w,v in controls.items()},tracks=tracks,
        priorCard=previous,stress=edges,logical=logical,replays=replays,priorStep=incoming,delayed=delays,reused=reuse)
    out.mkdir(exist_ok=True,parents=True)
    archive=out/'observations250.json.gz'
    put(archive,measurements)
    checks={name:(work/('reg'+name)).read_text().splitlines()[-1]for name in ['249','250']}
    checks['steps']=(work/'step250').read_text().splitlines()[-1]
    assert all(v.startswith('PASS') for v in checks.values())
    results=dict(build=250,archiveSha256=hashlib.sha256(archive.read_bytes()).hexdigest(),checks=checks,
        field=stats(rows),byBlock={k:stats(v) for k,v in blocks.items()},stress=stats(edges),logical=stats(logical),
        controls={str(w):stats(d.values()) for w,d in controls.items()},card={k:len(q)for k,q in previous.items()},
        delayed={k:{n:stats(items) for n,items in v.items()}for k,v in delays.items()},
        desktop=dict(games=len(replays),frames=sum(q['frames']for q in replays),
            partial=sum('continued'in q for q in reference['replays']),
            extra=sum(q['total']-q['frames'] for q in reference['replays']if 'continued'in q)))
    (out/'checks250.json').write_text(json.dumps(results,indent=2)+'\n')
    print(results['field'],results['desktop'])
if __name__=='__main__':collect(Path(sys.argv[1]),Path(sys.argv[2])if len(sys.argv)>2 else validation)
