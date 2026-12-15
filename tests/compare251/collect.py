"""Assemble the evidence only when the named cohorts are complete."""
from collections import Counter
from pathlib import Path
import hashlib,json,gzip,sys
from samples import examples
here=Path(__file__).resolve().parent
validation=here.parents[1]/'validation'
blocks=('base','lanes','edge','train','add','lifetime','web','area','cross','rallies','repeat','boarding','fast','mid')
paired_groups=('train','add','web','area','cross','rallies','fast','mid')
sha=lambda data:hashlib.sha256(data).hexdigest()
def load(p):return json.loads(gzip.decompress(p.read_bytes())if p.suffix=='.gz' else p.read_bytes())
def read(folder):
    rows={}
    for file in sorted(folder.glob('*-q4.jsonl')):
        for line in file.open():
            row=json.loads(line)
            row['suite']=file.stem.split('-')[0]
            if not row['different']:row.pop('details',None)
            assert row['case'] not in rows,(folder,row['case'])
            rows[row['case']]=row
    return rows

def flags(q):
    a=q['audit']
    return [k for k,v in (('unit fields',q['different']),('clocks',q['sync']),
        ('draw layers',q['layers']['different']),('primary assignment',a['role']),
        ('path',a['pathCounts']),('effects',a.get('effects',{}).get('different')),
        ('projectiles',a.get('flights',{}).get('different')),('spell placement',a.get('web',{}).get('first')))if v]

def stats(rows):
    counts=Counter()
    types=set()
    for r in rows:
        a=r['audit'];e=a.get('effects',{});f=a.get('flights',{})
        types.update(f.get('types',[]))
        counts.update(cases=1,frames=r['frames'],actors=a['actors'],paths=a['pathChecks'],
            different=bool(flags(r)),projection=bool(r['different']),role=bool(a['role']),
            route=bool(a['pathCounts']),live=bool(r['layers']['different']),sync=bool(r['sync']),
            hp=any(k in r['first'] for k in ('0x8','0x9','0xa','0xb')),
            detached=r['layers']['detached'],fxTicks=e.get('sprites',0),fxImages=e.get('images',0),
            fxCases=bool(e.get('sprites')),fxDiff=bool(e.get('different')),
            shotTicks=f.get('records',0),shotCases=bool(f.get('records')),shotDiff=bool(f.get('different')),
            spellDiff=bool(a.get('web',{}).get('first')),
            auxiliaryCases=bool(a.get('rawPrimary')))
    return dict(counts,shotTypes=sorted(types))

def fade_inputs(root):
    found=[dict(case=r['case'],suite='check',extended=r['extended'],linked=r['linked'])
           for k in blocks for r in read(root/k).values() if r['audit']['rawPrimary']]
    (root/'fade.json').write_text(json.dumps(dict(cases=found))+'\n')
    print('Supplemental header reads',len(found))

def paired(root):
    old,now=read(root/'oldDemo'),read(root/'demo')
    assert set(now)==set(old)==set(x[1] for x in examples)
    cases=[]
    for key,name,metric,actor,frame in examples:
        a,b=old[name],now[name]
        values=[]
        for (t,x,pc),(tick,y,ref) in zip(a['audit']['samples'][key],b['audit']['samples'][key],strict=True):
            assert tick==t and pc==ref,(key,t,pc,ref)
            values.append([t,x,y,ref])
        assert next(x[1]!=x[3]for x in values if x[0]==frame),key
        cases.append(dict(key=key,case=name,metric=metric,actor=actor,frame=frame,rows=values))
    return cases

def pc_impact(a,b):
    return {k:sum(func(a[key])!=func(b[key]) for key in a)for k,func in [
        ('unit',lambda r:r['pc']),('layers',lambda r:r['layers']['pc']),
        ('paths',lambda r:r['audit']['paths'][1]),('start',lambda r:r['start'])]}

def summarize(doc,old):
    before={x['case']:x for v in old['blocks'].values()for x in v}
    stress={x['case']:x for x in old['stress']}
    current=[r for block in doc['blocks'].values()for r in block]
    lookup={x['case']:x for x in current}
    full=list(before.values());extra=doc['prior']
    prior={**before,**stress,**{r['case']:r for r in extra}}
    cases=[r for r in prior.values()if flags(r)]
    replay=load(validation/'parity249.json')['replays']
    diverged=[q['id'] for q,r in zip(replay,doc['replays'],strict=True) if q['ref']!=r['hashes']]
    cap=doc['recordings']
    groups=[]
    for name,keys in [('Previous field tests',('base','lanes')),('Stress cases',('edge',)),
                      ('Production and direct hits',('train','add','rallies')),
                      ('Disruption Web',('web',)),('Plague, Swarm, Stasis and Maelstrom',('area',)),
                      ('EMP, Psionic Storm and Ensnare',('cross',)),('Ordinary attacks near expiry',('lifetime',)),
                      ('Longer fights, hauling and pickups',('repeat',)),('Targets boarding transports',('boarding',)),
                      ('Fast ground and air targets',('fast',)),('Three- and four-unit queues',('mid',))]:
        subset=[q for k in keys for q in doc['blocks'][k]]
        compared=[prior[x['case']] for x in subset if x['case'] in prior]
        assert not compared or len(compared)==len(subset)
        groups.append([name,len(subset),sum(bool(flags(q))for q in compared) if compared else None,
                       sum(bool(flags(q))for q in subset)])
    return dict(build=251,version='1.9.70',total=stats(current),
        blocks={key:stats(rs)for key,rs in doc['blocks'].items()},
        original=stats(full),stress=stats(list(stress.values())),newBefore=stats(extra),
        known=dict(cases=len(cases),remaining=sum(bool(flags(lookup[r['case']])) for r in cases)),
        changedPC=pc_impact(before|stress,lookup),
        capacity=dict(cases=sum('58'in x['case'].split()[4:6] for x in doc['blocks']['base']),
                      smallDifferences=len(doc['smallPool'])),
        guardTests=len(doc['guards']),
        groups=groups,
        captures=dict(count=len(cap),samples=sum(q['result']['samples'] for q in cap),
            matched=sum(q['result']['matched'] for q in cap)),
        events=[{k:e[k]for k in ('id','first','detail','old','new','spell')}for e in doc['events']],
        replay=dict(diverged=diverged,games=len(replay),partial=sum('continued'in q for q in replay),
            frames=sum(q['frames'] for q in replay),extra=sum(q['total']-q['frames'] for q in replay if 'continued'in q)),
        checks=doc['checks'])

def collect(work,out=validation):
    assert __debug__
    old=load(validation/'observations250.json.gz')
    data={}
    prior=[]
    for name in blocks:
        expected=load(work/(name+'.json'))['cases']
        actual=read(work/name)
        assert len(actual)==len(expected),(name,len(actual),len(expected))
        rows=[actual[q['case']]for q in expected]
        for r,q in zip(rows,expected):
            assert (q['suite'],q.get('extended',True),q.get('linked',True))==(r['suite'],r['extended'],r['linked'])
        data[name]=rows
        if name in paired_groups:
            earlier=read(work/(name+'250'))
            assert earlier.keys()==actual.keys()
            prior.extend(earlier[q['case']] for q in expected)
    # Both sides of a capacity comparison are retained. The PC only
    # changes its preallocated lists. Require identical native traces.
    small=[]
    expanded=read(work/'capacity')
    assert set(expanded)=={q['case'] for q in load(work/'capacity.json')['cases']}
    for i,r in enumerate(data['base']):
        if r['case'] not in expanded:continue
        e=expanded.pop(r['case'])
        if flags(r):
            small.append(r)
        for k in ('native','case','extended','linked','frames','start','suite'):
            assert e[k]==r[k]
        assert e['layers']['native']==r['layers']['native']
        assert e['audit']['hostRows']==r['audit']['hostRows']
        for field in ('paths','effects','flights'):
            select=lambda q:q['audit']['paths'][0] if field=='paths' else q['audit'][field]['hashes'][0]
            assert select(r)==select(e)
        data['base'][i]=e
    assert not expanded
    aux={}
    for folder in sorted(work.glob('fade*')):
        if not folder.is_dir():continue
        for key,row in read(folder).items():
            assert key not in aux
            aux[key]=row
    for block in data.values():
        for row in block:
            if row['audit']['rawPrimary']:
                other=aux.pop(row['case'])
                # Only add the explicitly re-read parameters to a verified repeat.
                extra=other['audit'].pop('parameters')
                assert all(other[k]==v for k,v in row.items() if k!='suite')
                row['audit']['parameters']=extra
    assert not aux
    desktop=load(validation/'parity249.json')
    games=[load(work/'replays'/(q['id']+'.json'))for q in desktop['replays']]
    checks={k:(work/('res'+k)).read_text().strip().splitlines()[-1] for k in ('249','250','251','step')}
    checks['network']=[line for line in (work/'proto').read_text().splitlines() if line.startswith('PASS') and ' devices:' not in line]
    revisited=read(work/'pc250regular')|read(work/'pc250classic')
    doc=dict(revisited=[revisited[k] for k in sorted(revisited)],build=251,exe=old['exe'],blocks=data,smallPool=small,prior=prior,examples=load(work/'spell_examples.json')+paired(work),guards=load(work/'guards.json'),
        replays=games,recordings=load(work/'recordings.json'),events=load(work/'events.json'),checks=checks)
    summary=summarize(doc,old)
    blob=gzip.compress((json.dumps(doc,separators=(',',':'))+'\n').encode(),mtime=0)
    (out/'observations251.json.gz').write_bytes(blob)
    (out/'checks251.json').write_text(json.dumps(dict(summary,archiveSha256=sha(blob)),indent=2)+'\n')
    print(summary['total'],summary['known'],summary['changedPC'])

if __name__=='__main__':
    if sys.argv[1]=='--fade-inputs':fade_inputs(Path(sys.argv[2]))
    else:collect(Path(sys.argv[1]),Path(sys.argv[2])if len(sys.argv)>2 else validation)
