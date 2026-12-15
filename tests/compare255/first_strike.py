"""Repeat the opening using 24 startup states per build. No PC game is run here."""
import csv,os,sys,subprocess,concurrent.futures as cf
from pathlib import Path
data,old,new,out=map(lambda x:Path(x).resolve(),sys.argv[1:])
def measure(pair):
    tag,n=pair
    seed=(1797266301+65537*n)&0xffffffff
    env=dict(os.environ,SD_INIT_SEED=str(seed))
    env.pop('SD_TRACE_SEED',None)
    proc=subprocess.run([old if tag==254 else new,data,data/'BroodWar.mpq','401','-1','0','0','4000'],
                         env=env,check=True,text=True,capture_output=True)
    stages=[]
    for line in proc.stdout.splitlines():
        if not line[:1].isdigit():continue
        row=line.split()
        if int(row[7]):stages.append(int(row[0]))
    assert stages[0]==1883 and stages[-1]<4000
    return tag,seed,min(stages),max(stages)+1
with cf.ThreadPoolExecutor(int(os.environ.get('JOBS',3))) as pool,out.open('w') as f:
    w=csv.writer(f)
    w.writerow(['build','seed','start','clear'])
    w.writerows(pool.map(measure,[(tag,n)for tag in (254,255)for n in range(24)]))
