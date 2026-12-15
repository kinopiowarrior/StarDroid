"""Reproduce a live comparison. Rewind the PC seed once, before the two map setup updates."""
import csv, gzip, json, os, subprocess, sys, concurrent.futures
from pathlib import Path
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here.parent/'compare254'))
from compare_live import read,compare
base=here.parent/'compare254/pc'
# Fixed counts measured in the 254 startup path. Do not derive them from the build under test.
draws={'401':987,'50':154,'501':4079,'505':1856,'510':2716,'8':740,'9':869}
def initial(seed,n):
    inv=pow(22695477,-1,1<<32)
    for _ in range(n):
        seed=((seed-1)*inv)&0xffffffff
    return seed

def table(path):
    with gzip.open(path,'rt')as f:
        r=csv.reader(f)
        next(r)
        return {int(row[0]):list(map(int,row))for row in r}

def run(exe,data,d):
    d.mkdir(exist_ok=True,parents=True)
    def one(item):
        tag=str(item['code'])
        code=tag.rstrip('bc')
        pc=table(base/(tag+'-pc.csv.gz'))
        n=draws[code]
        seed=initial(pc[0][2],n)
        # The captured clock seeds were taken over a single test session.
        assert 1797266000<=seed<=1797274000
        env=dict(os.environ,SD_INIT_SEED=str(seed))
        env.pop('SD_TRACE_SEED',None)
        path=d/(tag+'.sd')
        archive=data/('StarCraft.mpq' if int(code)<300 else 'BroodWar.mpq')
        with path.open('w')as f:
            subprocess.run([exe,data,archive,code,'-1','0','0',str(max(pc))],env=env,stdout=f,check=True)
        sd=read(path)
        r=compare(d,tag,pc,sd)
        r['init_seed']=seed
        r['setup_draws']=n
        r['unpaired_pc']=len(pc)-r['pairs']
        r['all_fields_match']=sum(pc[t]==sd[t] for t in pc.keys()&sd.keys())
        print(tag,r['pairs'],r['all_fields_match'],r['composition'],r['stocks'],r['random'],flush=True)
        return r
    with concurrent.futures.ThreadPoolExecutor(int(os.environ.get('JOBS','3')))as pool:
        rows=list(pool.map(one,json.loads((base/'references.json').read_text())))
    (d/'paired.json').write_text(json.dumps(rows,indent=2)+'\n')
if __name__=='__main__':
    run(*[Path(s).resolve() for s in sys.argv[1:]])
