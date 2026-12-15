"""Replay each case on two compiled hosts and the user's PC 1.16.1 binary."""
import argparse, collections, hashlib, json, os, subprocess, sys, tempfile
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor

HERE=Path(__file__).resolve().parent

def compare(job):
    (game, group),cases=job
    dst=args.out/(game+'-'+group+'.jsonl')
    with tempfile.TemporaryDirectory(dir=args.out) as tmp:
        root=Path(tmp)
        terrain=root/'terrain'
        source='weave' if game=='weave' else str(args.replays/(game+'.rep'))
        def make(binary,key):
            with (root/key).open('wb') as output:
                subprocess.run([binary,args.core,source,root/(key+'.terrain')],
                               input=('\n'.join(cases)+'\n').encode(),stdout=output,check=True)
        def run(key):
            trace=root/key
            q=subprocess.run([sys.executable,HERE/'pc_orders.py',args.pc_exe],
                env={**os.environ,'STARDROID_CHECK236':str(args.dat_root.resolve()),
                     'SD_TERRAIN':str(root/(key+'.terrain'))},
                stdin=trace.open('rb'),stdout=subprocess.PIPE,check=True)
            result=list(map(json.loads,q.stdout.splitlines()))
            assert [z['case'].split(' ',1)[1] for z in result]==cases
            return result
        make(args.probe,'current')
        result=run('current')
        if args.previous_probe:
            make(args.previous_probe,'previous')
            for key in ['current','previous']:
                file=root/(key+'.terrain')
                if key=='current':terrain_hash=hashlib.sha256(file.read_bytes()).digest()
                elif terrain_hash!=hashlib.sha256(file.read_bytes()).digest():
                    raise RuntimeError('Terrain initialization changed')
            def hashes(name):
                with (root/name).open('rb') as stream:
                    sums=[]
                    initial=[]
                    for line in stream:
                        if line.startswith(b'! '):
                            sums.append(hashlib.sha256());initial.append(hashlib.sha256())
                        if sums:
                            sums[-1].update(line)
                            if not line.startswith(b'@ ') or line.startswith(b'@ 0 '):
                                initial[-1].update(line)
                    return [z.digest() for z in sums],[z.digest() for z in initial]
            current,cs=hashes('current')
            previous,ps=hashes('previous')
            if cs!=ps:raise RuntimeError('Basic seed changed across builds')
            old=result if current==previous else run('previous')
            for row,prior in zip(result,old,strict=True):
                if row['pc']!=prior['pc']:raise RuntimeError('PC run did not repeat')
                row['before']={k:prior[k] for k in ('different','sync','native','first')}
        dst.write_text(''.join(json.dumps(row,separators=(',',':'))+'\n' for row in result))
        bad=sum(bool(z['different']) for z in result)
        before=sum(bool(z.get('before',{}).get('different')) for z in result)
        print(game,group,len(cases),sum(z['frames'] for z in result),'before',before,'after',bad,flush=True)
        return bad

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    for key in ('out','core','probe','pc-exe','dat-root','replays'):
        parser.add_argument('--'+key,required=True,type=Path)
    parser.add_argument('--previous-probe',type=Path)
    parser.add_argument('--jobs',type=int,default=1)
    parser.add_argument('--map',action='append')
    parser.add_argument('--group',action='append')
    args=parser.parse_args()
    args.out.mkdir(exist_ok=True,parents=True)
    work=collections.defaultdict(list)
    for row in (HERE/'commands.tsv').read_text().splitlines():
        game,group,key=row.split('\t')
        if args.map and game not in args.map: continue
        if args.group and group not in args.group: continue
        work[game,group].append(key)
    if not work:parser.error('No cases selected')
    with ThreadPoolExecutor(max_workers=args.jobs) as executor:
        errors=sum(executor.map(compare,work.items()))
    if errors:raise SystemExit(f'{errors} divergent cases')
