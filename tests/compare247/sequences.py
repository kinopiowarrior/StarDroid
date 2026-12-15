"""New PC 1.16.1 sequences. Reuse the established loader, unit projection and PC runner."""
from pathlib import Path
import sys,collections,json,concurrent.futures,argparse
base=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(base/'compare246'))
import series
def plan():
    # Keep positions from playable map patches. Vary seed, order duration and
    # group size. Small jobs bound the native trace in the temporary folder.
    seen=set()
    for k,row in enumerate((base/'compare245/series.tsv').read_text().splitlines()):
        level,group,raw=row.split('\t')
        o,frames,n,a,b,x,y,xx,yy,rng=map(int,raw.split())
        if group not in ('battle','clash','paths','mine','other'):continue
        if group in ('mine','other','paths') and k%4!=0:continue
        if group=='clash' and k%2:continue
        if n>8:continue
        args=[o,frames+31,n,a,b,x,y,xx,yy,(rng*214013+2531011)&0x7fffffff]
        key=' '.join(map(str,args))
        if key not in seen:
            seen.add(key)
            yield (level,group),key
    for i in range(16):
        # Full flight and ground interactions, with both players human.
        a,b=[(58,43),(58,8),(58,42),(58,58)][i//4]
        yield ('weave','air'),' '.join(map(str,[20+i%4,240,2,a,b,1104,1712,1424,1776,1009+i*17]))
    # Match the three extra setups in cohorts.py.
    for raw in (base/'compare247/targeted.txt').read_text().splitlines():
        name={'70':'recall','71':'self','72':'transfer'}[raw.split()[0]]
        yield ('weave',name),raw
def batches():
    counts=collections.Counter()
    groups=collections.defaultdict(list)
    for (level,group),raw in plan():
        name=level,group+str(counts[level,group]//6)
        groups[name].append(raw)
        counts[level,group]+=1
    return groups
if __name__=='__main__':
    p=argparse.ArgumentParser()
    for key in ('out','core','probe','pc-exe','dat-root','replays'):
        p.add_argument('--'+key,required=True,type=Path)
    p.add_argument('--jobs',type=int,default=1)
    args=p.parse_args()
    series.args=args
    args.previous_probe=None
    args.out.mkdir(exist_ok=True,parents=True)
    groups=batches()
    with concurrent.futures.ThreadPoolExecutor(max_workers=args.jobs) as executor:
        list(executor.map(series.compare,groups.items()))
    results=[]
    for (game,group),cases in groups.items():
        items=[json.loads(q) for q in (args.out/(game+'-'+group+'.jsonl')).read_text().splitlines()]
        assert [v['case'].split(' ',1)[1] for v in items]==cases
        assert all(v['frames']==int(raw.split()[1]) for raw,v in zip(cases,items))
        for v in items:v.update(game=game,group=group)
        results.extend(items)
    report=dict(sequences=len(results),frames=sum(x['frames'] for x in results),
                split=sum(x['different'] for x in results),sync=sum(x['sync'] for x in results),cases=results)
    (args.out/'results.json').write_text(json.dumps(report,indent=2)+'\n')
    print({k:v for k,v in report.items() if k!='cases'})
    if report['split'] or report['sync'] or any(v['native']!=v['pc'] for v in results):raise SystemExit('Frame differences recorded')
