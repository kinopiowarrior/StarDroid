"""Run the campaign opener on all entries in missions.json. No user input or cheats."""
from pathlib import Path
import sys,os,subprocess,json,concurrent.futures,time
root=Path(__file__).resolve().parents[2]
core,probe,out=map(lambda x:Path(x).resolve(),sys.argv[1:4])
frames=int(sys.argv[4])
out.mkdir(exist_ok=True,parents=True)
def one(row):
    code=str(row['code'])
    start=time.monotonic()
    archive=core/('StarCraft.mpq' if row['game']=='starcraft' else 'BroodWar.mpq')
    dest=out/code
    with dest.with_suffix('.log').open('wb') as log:
        proc=subprocess.run([probe,core,archive,code,str(frames),dest],cwd=root,stdout=log,stderr=log)
    print(code,row['title'],proc.returncode,round(time.monotonic()-start,2),flush=True)
    return proc.returncode==0
with concurrent.futures.ThreadPoolExecutor(max_workers=int(os.getenv('JOBS',3))) as pool:
    rows=[x for x in json.loads((root/'missions.json').read_bytes()) if not sys.argv[5:] or str(x['code']) in sys.argv[5:]]
    successes=list(pool.map(one,rows))
    print(sum(successes),'of',len(rows),'successful')
    if not all(successes):sys.exit(1)
