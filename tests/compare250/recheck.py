"""Verify the whole input and output stream after a change to the native probe."""
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor,as_completed
from pathlib import Path
import argparse, hashlib, json, os, subprocess, tempfile

def main():
    cli=argparse.ArgumentParser(description=__doc__)
    for k in ['core','input','probe','out']:cli.add_argument('--'+k,required=True,type=Path)
    cli.add_argument('--before',type=Path,help='An earlier build of the same probe')
    cli.add_argument('--jobs',type=int,default=2)
    args=cli.parse_args()
    batches=defaultdict(list)
    for i,q in enumerate(json.loads(args.input.read_bytes())['cases']):
        batches[i//128,q.get('extended',True),q.get('linked',True)].append(q['case'])
    def test(job):
        (i,extra,linked),items=job
        env={k:v for k,v in os.environ.items() if not k.startswith('SD_')}
        env.update(SD_POSES='1',SD_LAYERS='1')
        if extra:env['SD_EXTRA249']='1'
        if linked:env['SD_LINKS249']='1'
        buf=''.join(q.split(' ',1)[1]+'\n' for q in items).encode()
        def run(exe):
            with tempfile.TemporaryDirectory()as tmp:
                path=Path(tmp)/'geo'
                with subprocess.Popen([exe.resolve(),args.core.resolve(),'weave',path],
                        stdin=subprocess.PIPE,stdout=subprocess.PIPE,env=env)as p:
                    p.stdin.write(buf)
                    p.stdin.close()
                    sha=hashlib.file_digest(p.stdout,'sha256').hexdigest()
                    if p.wait()!=0:raise RuntimeError(('Failed',i))
                    return [sha,hashlib.sha256(path.read_bytes()).hexdigest()]
        result=run(args.probe)
        if args.before and result!=run(args.before):raise RuntimeError(('Changed stream',i,extra,linked))
        return [i,extra,linked,len(items),hashlib.sha256(buf).hexdigest(),*result]
    results=[]
    with ThreadPoolExecutor(max_workers=args.jobs)as pool:
        todo=[pool.submit(test,k) for k in batches.items()]
        for j,q in enumerate(as_completed(todo),1):
            results.append(q.result())
            if j%10==0:print(j,len(todo),flush=True)
    args.out.write_text(json.dumps(sorted(results),separators=(',',':'))+'\n')
    print('Verified',sum(q[3] for q in results),'native streams')
if __name__=='__main__':main()
