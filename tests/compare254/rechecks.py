"""Regenerate reached checkpoints and test independent save/restore continuations."""
import sys,os,csv,concurrent.futures,subprocess,json
from pathlib import Path
source,exe,data,folder,out=[Path(x).resolve() for x in sys.argv[1:]]
out.mkdir(exist_ok=True,parents=True)
tasks=set()
for f in folder.glob('*.save.gz'):
 run,t,_,_=f.name.split('.')
 c,s,h=map(int,run.split('-'))
 tasks.add((c,s,h,int(t)+1))
# Extra near-departure saves, including very short missions, one per mission/mode.
for f in sorted(folder.glob('*.events')):
 c,s,h=map(int,f.stem.split('-'))
 if s!=1:continue
 frames,ticks=map(int,(f.with_suffix('.summary')).read_text().split()[:2])
 chosen=min(650,frames//2)
 for line in f.read_text().splitlines():
  tick,p,phase,stage,goal,started,requested,members,flag=map(int,line.split())
  if phase==1 and requested and tick+96<ticks:
   chosen=tick+1;break
 if chosen>0:tasks.add((c,s,h,chosen))
def run(t):
 c,s,h,step=t
 ident='-'.join(map(str,t))
 target=out/(ident+'.row')
 if target.exists():return
 archive=data/('StarCraft.mpq' if c<300 else 'BroodWar.mpq')
 p=subprocess.run([exe,data,archive,str(c),str(s),str(h),str(step),'720'],cwd=source,capture_output=True,text=True)
 if p.returncode or not p.stdout.strip():
  (out/(ident+'.error')).write_text(p.stderr)
  print('ERROR',ident,p.stderr[-280:],flush=True);return
 a=p.stdout.strip().splitlines()[-1].split()
 assert len(a)==10 and tuple(int(x) for x in a[:4])==t
 if a[-3:]!=['1','-1','-1']:print('CHECK',ident,*a[-3:],flush=True)
 target.write_text(' '.join(a)+'\n')
with concurrent.futures.ThreadPoolExecutor(max_workers=int(os.environ.get('JOBS',3))) as pool:
 list(pool.map(run,sorted(tasks,key=lambda a:(a[0]!=510,a[3],a))))
print(len(list(out.glob('*.row'))),'of',len(tasks),'reached checkpoints tested',flush=True)

failed=[]
for case in tasks:
 ident='-'.join(map(str,case))
 file=out/(ident+'.row')
 if not file.exists() or file.read_text().strip().split()[-3:]!=['1','-1','-1']:
  failed.append(ident)
if failed:raise SystemExit('Check failed for '+', '.join(failed))
