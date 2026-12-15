"""Compare per-unit trajectories, with missing identities counted as differences."""
from pathlib import Path
import csv,gzip,os,sys,subprocess
suite=Path(__file__).resolve().parent
sys.path.insert(0,str(suite.parent/'compare255'))
from measure import initial,draws

def load(p):
    with gzip.open(p,'rt') as f:return [tuple(map(int,r)) for r in list(csv.reader(f))[1:]]

def generate(exe,data,out):
    out.mkdir(parents=True,exist_ok=True)
    for tag,mission in [('trump',8),('strike',401)]:
        rows=load(suite/'pc'/(tag+'.csv.gz'))
        seed=initial(rows[0][0],draws[str(mission)])
        game=data/('StarCraft.mpq' if mission==8 else 'BroodWar.mpq')
        result=subprocess.run([exe,data,game,str(mission),'-1','0','0',str(max(r[1]for r in rows))],
            env=dict(os.environ,SD_INIT_SEED=str(seed),SD_POSITIONS256='1'),capture_output=True,check=True)
        frame0=next(r for r in result.stdout.splitlines() if r.startswith(b'0 '))
        assert int(frame0.split()[2])==rows[0][0]
        seen={}
        for line in result.stderr.splitlines():
            if line.startswith(b'POS256 '):
                t,uid,owner,typ,x,y,order=map(int,line.split()[1:])
                seen[t,uid,owner,typ]=x,y,order
        with gzip.open(out/(tag+'.csv.gz'),'wt') as f:
            w=csv.writer(f)
            w.writerow('seed frame uid owner type x y order'.split())
            for seed,t,uid,p,typ,x,y,o in rows:
                w.writerow([seed,t,uid,p,typ,*seen.get((t,uid,p,typ),[-1]*3)])

def summary(folder):
    results={}
    for tag in ('trump','strike'):
        pc=load(suite/'pc'/(tag+'.csv.gz'))
        test=load(folder/(tag+'.csv.gz'))
        assert len(pc)==len(test) and all(a[:5]==b[:5] for a,b in zip(pc,test))
        for name,types,limit in [('all',None,160),('workers',{7},160),('dropships',{11},160),('firebats',{32},160),('allLater',None,260)]:
            checks=[(a,b) for a,b in zip(pc,test) if (types is None or a[4] in types) and
                (160<a[1]<=limit if name=='allLater' else a[1]<=limit)]
            assert checks
            results[tag+'_'+name]=dict(positions=len(checks),exact=sum(a==b for a,b in checks),
                units=len({a[2] for a,b in checks}),frames=len({a[1] for a,b in checks}),
                first=min((a[1] for a,b in checks if a!=b),default=None))
    return results
if __name__=='__main__':
    generate(*[Path(p).resolve() for p in sys.argv[1:]])
    print(summary(Path(sys.argv[3])))
