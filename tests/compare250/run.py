"""Run live PC and StarDroid trajectories from controlled opening states."""
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor, as_completed
from collections import Counter, defaultdict
import os, sys, json, subprocess, tempfile, argparse, hashlib
here=Path(__file__).resolve().parent
validation=here.parents[1]/'validation'

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    for arg in ['core','pc-exe','probe','dat-root','geometry','out']:
        parser.add_argument('--'+arg,type=Path,required=True)
    parser.add_argument('--input',type=Path)
    parser.add_argument('--jobs',type=int,default=3)
    parser.add_argument('--batch',type=int,default=60)
    parser.add_argument('--order-tick',type=int,choices=[1,2,5,9],default=1)
    parser.add_argument('--warm',type=int,nargs='+',default=[4])
    parser.add_argument('--tank',action='store_true')
    parser.add_argument('--logical-queue',action='store_true',help='Compare occupied hangar slots in queue order')
    parser.add_argument('--track',action='store_true')
    parser.add_argument('--suite',action='append')
    parser.add_argument('--limit',type=int)
    parser.add_argument('--case')
    parser.add_argument('--map',default='weave')
    parser.add_argument('--pc',type=Path,default=here/'pc.py')
    args=parser.parse_args()
    if args.order_tick!=1 and not args.tank:parser.error('Delayed commands require --tank')
    data=json.loads((validation/'layers249.json').read_bytes())
    if hashlib.sha256(args.pc_exe.read_bytes()).hexdigest()!=data['exe']:
        raise SystemExit('Unexpected PC executable')
    source=data['cases'] if not args.input else json.loads(args.input.read_bytes())['cases']
    plots={m['case']:m for m in json.loads((validation/'tracks249.json').read_bytes())['tracks']}
    groups=defaultdict(list)
    counts=Counter()
    out=args.out.resolve()
    out.mkdir(parents=True,exist_ok=True)
    for item in source:
        name=item['suite']
        if args.tank and 'baseline' not in item:continue
        if args.track and item['case'] not in plots:continue
        if args.case and item['case']!=args.case:continue
        if args.suite and name not in args.suite:continue
        if args.limit and counts[name]>=args.limit:continue
        groups[name,item.get('extended',True),item.get('linked',True),counts[name]//(1 if args.track else args.batch)].append(item)
        counts[name]+=1
    if not groups or set(args.suite or [])-set(counts):raise SystemExit('Empty selection')
    def run(entry):
        (name,extended,linked,batch),items=entry
        env={k:v for k,v in os.environ.items()if not k.startswith('SD_')}
        env['SD_ORDER_TICK250']=str(args.order_tick)
        if extended:env['SD_EXTRA249']='1'
        if linked:env['SD_LINKS249']='1'
        if args.logical_queue:env['SD_PROFILE']='timing'
        prefix=f'{name}-{int(extended)}{int(linked)}-{batch:04}'
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)
            env.update(SD_TERRAIN=str(path/'geo'),SD_GEOMETRY=str(args.geometry.resolve()),
                STARDROID_CHECK236=str(args.dat_root.resolve()),SD_LAYERS='1',SD_POSES='1')
            lines=''.join(item['case'].split(' ',1)[1]+'\n'for item in items)
            with (path/'trace').open('wb')as f,(out/(prefix+'.log')).open('wb')as log:
                subprocess.run([args.probe.resolve(),args.core.resolve(),args.map,path/'geo'],env=env,
                    input=lines.encode(),stdout=f,stderr=log,check=True)
            for w in args.warm:
                if args.track:
                    track=out/(plots[items[0]['case']]['id']+f'-{w}.jsonl')
                    track.write_bytes(b'')
                    env['SD_TRACK249']=str(track)
                env['SD_START_SEARCHES']=str(w)
                target=out/(prefix+f'-q{w}.jsonl')
                with (path/'trace').open('rb')as src,target.open('wb')as dst,(out/(prefix+'.log')).open('ab')as log:
                    subprocess.run([sys.executable,args.pc.resolve(),args.pc_exe.resolve()],env=env,
                        stdin=src,stdout=dst,stderr=log,check=True)
                cases=list(map(json.loads,target.read_bytes().splitlines()))
                for x,y in zip(items,cases,strict=True):
                    if y['case']!=x['case']:raise RuntimeError((x['case'],y['case']))
                    if args.order_tick!=1:continue
                    if 'native' in x and (y['native']!=x['native'] or y['layers']['native']!=x['layers']['native']):
                        if w==0:raise RuntimeError(('Cold projection changed',x['case']))
                        print('Projection differs from cold trace',x['case'],flush=True)
                    if w==0 and 'pc' in x and (y['pc']!=x['pc'] or y['layers']['pc']!=x['layers']['pc']):
                        raise RuntimeError(('Cold PC changed',x['case']))
        return sum(i['frames'] for i in cases)
    total=0
    with ThreadPoolExecutor(max_workers=args.jobs)as pool:
        tasks={pool.submit(run,k):k[0] for k in groups.items()}
        for i,t in enumerate(as_completed(tasks),1):
            try:total+=t.result()
            except Exception as e:print('Error',tasks[t],str(e),flush=True)
            if i%5==0:print(i,len(tasks),total,flush=True)
    print(dict(counts),total,'frames')
    if any(t.exception()for t in tasks):raise SystemExit(1)
if __name__=='__main__':main()
