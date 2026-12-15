"""Recompute native replay traces. The stored peer hashes belong to SC4J-SCR."""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import argparse,hashlib,json,os,subprocess,tempfile

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    for k in ['core','replays','probe']:parser.add_argument('--'+k,type=Path,required=True)
    parser.add_argument('--id',action='append')
    parser.add_argument('--jobs',type=int,default=1)
    a=parser.parse_args()
    path=Path(__file__).resolve().parents[2]/'validation/parity249.json'
    todo=[q for q in json.loads(path.read_bytes())['replays'] if not a.id or q['id'] in a.id]
    if not todo or set(a.id or [])-{q['id'] for q in todo}:raise SystemExit('Invalid replay ID')
    def sha(x):return hashlib.sha256(x).hexdigest()
    def run(q):
        src=a.replays/(q['id']+'.rep')
        if not src.is_file():src=a.replays/q['file']
        if sha(src.read_bytes())!=q['sha']:raise RuntimeError(('Replay hash mismatch',q['id']))
        with tempfile.TemporaryDirectory()as d:
            trace=Path(d)/'trace'
            subprocess.run([a.probe.resolve(),a.core.resolve(),src.resolve(),trace,str(q['total'])],
                env=dict(os.environ,SD_EXTRA_TRACE=str(trace)+'.deep'),stdout=subprocess.DEVNULL,check=True)
            lines=trace.with_suffix('.cross').read_bytes().splitlines(keepends=True)
            detail=trace.with_suffix('.deep').read_bytes()
            if len(lines)!=q['total']+1 or len(detail)!=48*len(lines):raise RuntimeError(('Duration',q['id']))
            def measure(end):return [sha(b''.join(lines[:end+1])),sha(detail[:48*(end+1)])]
            if measure(q['frames'])!=q['hashes']:raise RuntimeError(('Main comparison',q['id']))
            if 'continued' in q:
                saved=q['continued']['traces']
                if measure(q['total'])!=[saved[k][1]for k in ('main','detail')]:
                    raise RuntimeError(('Continuation',q['id']))
            return q['frames']
    with ThreadPoolExecutor(max_workers=a.jobs)as pool:
        print('Reproduced',len(todo),'replays and',sum(pool.map(run,todo)),'comparable frames')
if __name__=='__main__':main()
