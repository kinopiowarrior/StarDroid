"""Recompute each native replay and compare both streams to the stored desktop digests."""
from concurrent.futures import ThreadPoolExecutor,as_completed
from pathlib import Path
import argparse,hashlib,json,os,subprocess,tempfile
root=Path(__file__).resolve().parents[2]

def main():
    p=argparse.ArgumentParser(description=__doc__)
    for k in ['core','replays','probe','out']:p.add_argument('--'+k,type=Path,required=True)
    p.add_argument('--id',action='append')
    p.add_argument('--jobs',type=int,default=3)
    a=p.parse_args()
    a.out.mkdir(parents=True,exist_ok=True)
    data=json.loads((root/'validation/parity249.json').read_bytes())
    todo=[q for q in data['replays'] if not a.id or q['id'] in a.id]
    if not todo or set(a.id or [])-{q['id'] for q in todo}:raise SystemExit('Invalid replay selection')
    def sha(x):return hashlib.sha256(x).hexdigest()
    def run(q):
        src=a.replays/(q['id']+'.rep')
        if not src.is_file():src=a.replays/q['file']
        if sha(src.read_bytes())!=q['sha']:raise RuntimeError(('Replay hash mismatch',q['id']))
        target=a.out/(q['id']+'.json')
        with tempfile.TemporaryDirectory()as d:
            trace=Path(d)/'trace'
            with target.with_suffix('.log').open('wb') as log:
                subprocess.run([a.probe.resolve(),a.core.resolve(),src.resolve(),trace,str(q['total'])],
                    env={**{k:v for k,v in os.environ.items() if not k.startswith('SD_')},'SD_EXTRA_TRACE':str(trace)+'.deep'},
                    stdout=log,stderr=subprocess.STDOUT,check=True)
            lines=trace.with_suffix('.cross').read_bytes().splitlines(keepends=True)
            detail=trace.with_suffix('.deep').read_bytes()
            if len(lines)!=q['total']+1 or len(detail)!=48*len(lines):raise RuntimeError(('Duration',q['id']))
            def measure(end):return [sha(b''.join(lines[:end+1])),sha(detail[:48*(end+1)])]
            result=dict(id=q['id'],sha=q['sha'],frames=q['frames'],hashes=measure(q['frames']))
            if 'continued' in q:
                result['resumed']=measure(q['total'])
            target.write_text(json.dumps(result,separators=(',',':'))+'\n')
            if result['hashes']!=q['ref']:raise RuntimeError(('Main comparison',q['id']))
            if 'continued' in q:
                saved=q['continued']['traces']
                if result['resumed']!=[saved[k][0]for k in ('main','detail')]:
                    raise RuntimeError(('Continuation',q['id']))
            return q['frames']
    total=0
    with ThreadPoolExecutor(max_workers=a.jobs)as pool:
        tasks={pool.submit(run,r):r['id']for r in todo}
        for n,f in enumerate(as_completed(tasks),1):
            try:total+=f.result()
            except Exception as e:print(tasks[f],str(e),flush=True)
            if n%10==0:print(n,len(tasks),total,flush=True)
    print('Replayed',len(tasks),'games.',total,'verified frames')
    if any(f.exception()for f in tasks):raise SystemExit(1)
if __name__=='__main__':main()
