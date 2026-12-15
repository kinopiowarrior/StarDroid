"""Compare live town work orders from two unmodified campaign engines."""
import csv,subprocess,concurrent.futures,os,json,sys,collections
from pathlib import Path
root=Path(__file__).resolve().parents[2]
data,out,*runners=map(lambda s:Path(s).resolve(),sys.argv[1:])
missions=json.loads((root/'missions.json').read_text())
ticks=(375,900,1300,1600,1808,2415,3200)
def capture(pair):
    runner,m=pair
    active=set()
    stats=collections.defaultdict(collections.Counter)
    proc=subprocess.Popen([runner,data,str(m['code']),str(ticks[-1])],stdout=subprocess.PIPE,
                         stderr=subprocess.DEVNULL,text=True,cwd=root)
    for line in proc.stdout:
        if not line.startswith(('T ','U ')):continue
        fields=line.split()
        tick,player=map(int,fields[1:3])
        if tick not in ticks or player==m['player']:continue
        key=tick,player
        if fields[0]=='T':
            if 'act=1' in fields:active.add(key)
            continue
        if key not in active:continue
        unit,order=int(fields[3]),int(fields[7])
        if unit in (106,131,132,133,154):stats[key]['bases']+=1
        if unit not in (7,41,64):continue
        stats[key]['workers']+=1
        if 79<=order<=90:stats[key]['harvesting']+=1
        if order in (2,3,23,156,160):stats[key]['idle']+=1
        if 30<=order<=36:stats[key]['building']+=1
    if proc.wait():raise RuntimeError((runner,m['code']))
    return [[m['code'],tick,p,*(row[k] for k in ['bases','workers','harvesting','building','idle'])] for (tick,p),row in sorted(stats.items())]
if __name__=='__main__':
    with concurrent.futures.ThreadPoolExecutor(int(os.environ.get('JOBS','2'))) as pool:
        for j,runner in enumerate(runners):
            with out.with_name(out.name+str(j)+'.csv').open('w')as f:
                w=csv.writer(f)
                w.writerow('code frame owner bases workers harvesting building idle'.split())
                for rows in pool.map(capture,[(runner,m)for m in missions]):w.writerows(rows)
