"""Batch player-command scenarios. This runner writes private world data only under WORK."""
from pathlib import Path
import csv,json,os,subprocess,sys,concurrent.futures,time,gzip,shutil
source,exe,data,work=[Path(f).resolve() for f in sys.argv[1:5]]
work.mkdir(exist_ok=True,parents=True)
missions=json.loads((source/'missions.json').read_bytes())
flagged={m['code'] for m in json.loads((source/'validation/campaign253.json').read_bytes())['runs']['before']['missions'] if m['spansOver3000']}
def task(args):
 m,style,hard,limit=args
 code=m['code']
 prefix=work/f'{code}-{style}-{hard}'
 archive=data/('StarCraft.mpq' if m['game']=='starcraft' else 'BroodWar.mpq')
 if prefix.with_suffix('.summary').exists() and prefix.with_suffix('.routes.gz').exists():return True
 start=time.monotonic()
 with prefix.with_suffix('.log').open('wb') as f:
  proc=subprocess.run([exe,data,archive,str(code),str(style),str(hard),str(limit),prefix],cwd=source,stdout=f,stderr=f)
 ok=proc.returncode==0
 if ok:
  for file in [prefix.with_suffix('.routes'),*work.glob(prefix.name+'.*.save')]:
   with file.open('rb') as reader,gzip.open(str(file)+'.gz','wb',compresslevel=2) as out:shutil.copyfileobj(reader,out)
   file.unlink()
 print(prefix.name,'PASS' if ok else 'FAIL',round(time.monotonic()-start,2),prefix.with_suffix('.summary').read_text().strip() if ok else prefix.with_suffix('.log').read_text(errors='replace')[-250:],flush=True)
 return ok
jobs=[]
for kind in sys.argv[5:]:
 pattern,hard,scope,frames=kind.split('/')
 for m in missions:
  if scope=='flagged' and m['code'] not in flagged:continue
  if scope not in ['all','flagged'] and str(m['code']) not in scope.split(','):continue
  jobs.append((m,int(pattern),int(hard),int(frames)))
with concurrent.futures.ThreadPoolExecutor(max_workers=int(os.environ.get('JOBS',4))) as pool:
 results=list(pool.map(task,jobs))
print(sum(results),'of',len(results),'completed')
if not all(results):sys.exit(1)
