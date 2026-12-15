"""Rerun controlled two-engine cases from their initial states and compare full digests."""
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
from collections import Counter,defaultdict
import os,sys,json,subprocess,tempfile,argparse,hashlib

here=Path(__file__).resolve().parent
def main():
    parser=argparse.ArgumentParser(description=__doc__)
    for arg in ['core','pc-exe','probe','dat-root','geometry']:
        parser.add_argument('--'+arg,type=Path,required=True)
    parser.add_argument('--jobs',type=int,default=1)
    parser.add_argument('--suite',action='append')
    parser.add_argument('--limit',type=int,default=0,help='Maximum per suite')
    parser.add_argument('--previous',action='store_true',help='Compare all new findings with the 248 probe')
    parser.add_argument('--track',action='store_true',help='Repeat the four position tracks')
    parser.add_argument('--case',help='Exact case string with the leading actor count')
    args=parser.parse_args()
    data=json.loads((here.parents[1]/'validation/layers249.json').read_bytes())
    if hashlib.sha256(args.pc_exe.read_bytes()).hexdigest()!=data['exe']:
        raise SystemExit('PC executable hash mismatch')
    plots={q['case']:q['frames']for q in json.loads((here.parents[1]/'validation/tracks249.json').read_bytes())['tracks']}
    counts=Counter()
    groups=defaultdict(list)
    for item in data['cases']:
        name=item['suite']
        if args.track and item['case'] not in plots:continue
        if args.previous and 'baseline' not in item:continue
        if args.suite and name not in args.suite:continue
        if args.case and item['case']!=args.case:continue
        if args.limit and counts[name]>=args.limit:continue
        groups[name,item['extended'],counts[name]//(1 if args.track else 8)].append(item)
        counts[name]+=1
    if not groups or set(args.suite or [])-set(counts):raise SystemExit('Unknown case or suite')
    def run(entry):
        (name,extended,_),items=entry
        env={k:v for k,v in os.environ.items()if not k.startswith('SD_')}
        if extended:env['SD_EXTRA249']='1'
        if items[0].get('linked'):env['SD_LINKS249']='1'
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)
            if args.track:env['SD_TRACK249']=str(path/'track')
            env.update(SD_TERRAIN=str(path/'geo'),SD_GEOMETRY=str(args.geometry.resolve()),
                STARDROID_CHECK236=str(args.dat_root.resolve()),SD_LAYERS='1',SD_POSES='1')
            lines=''.join(item['case'].split(' ',1)[1]+'\n'for item in items)
            with (path/'trace').open('wb')as out:
                subprocess.run([args.probe.resolve(),args.core.resolve(),'weave',path/'geo'],env=env,
                    input=lines.encode(),stdout=out,check=True)
            with (path/'trace').open('rb')as src:
                result=subprocess.run([sys.executable,here/'pc.py',args.pc_exe.resolve()],env=env,
                    stdin=src,stdout=subprocess.PIPE,check=True)
            cases=list(map(json.loads,result.stdout.splitlines()))
            for x,y in zip(items,cases,strict=True):
                if args.track and list(map(json.loads,(path/'track').read_text().splitlines()))!=plots[x['case']]:
                    raise RuntimeError(('Frame track changed',x['case']))
                if args.previous:
                    base=x['baseline']
                    if y['case']!=x['case'] or any(y[key]!=base[key] for key in ('native','pc','different','sync')) or y['layers']['native']!=base['active'] or y['layers']['pc']!=base['pcActive']:
                        raise RuntimeError(('Previous build',x['case']))
                    continue
                for key in ('case','frames','native','pc','sync','first','different','layers','extended'):
                    if x[key]!=y[key]:raise RuntimeError((name,x['case'],key,x[key],y[key]))
            return sum(x['frames']for x in cases)
    with ThreadPoolExecutor(max_workers=args.jobs)as pool:
        total=sum(pool.map(run,groups.items()))
    print('Reproduced',dict(counts),total,'frames')
if __name__=='__main__':main()
